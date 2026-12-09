#include "gran/render/renderer.hpp"

namespace gran::render
{
    // Ресурсы создаются по требованию, в первом кадре / The resources are created on demand, in the first frame
    Renderer::Renderer(rhi::RenderBackend& backend, text::FontLibrary& fonts, const std::string& imageDirectory)
        : _backend(backend), _text(fonts), _images(backend, imageDirectory), _sizer(_text, _images),
          _atlas(1024, backend.supportsAtlasPages())
    {
    }

    // Текстуры возвращаются бэкенду (он освободит их после кадров, которые их читают)
    // The textures are returned to the backend (it releases them after the frames that read them)
    Renderer::~Renderer()
    {
        for (const auto& texture : _atlasTextures)
            if (texture.slot != NO_TEXTURE) _backend.releaseTexture(texture.slot);
        if (_rampTexture.slot != NO_TEXTURE)
            _backend.releaseTexture(_rampTexture.slot);
    }

    // Текстовый движок (раскладки, кэш) / The text engine (the layouts, the cache)
    TextEngine& Renderer::textEngine() noexcept
    {
        return _text;
    }

    // Измеритель для компоновки / The measurer for layout
    layout::ContentMeasurer& Renderer::measurer() noexcept
    {
        return _sizer;
    }

    // После смены поколения повторяем построение с закреплёнными координатами атласа.
    // After a generation change rebuild with stable atlas coordinates.
    rhi::FrameStatus Renderer::render(const ui::Node& root, const style::ComputedStyle& window, float scale,
        const FrameMarks& marks)
    {
        SceneResources resources{_text, _atlas, _ramps, _images, marks.caret, marks.selection, marks.mnemonics};
        resources.editSelection = marks.editSelection;
        resources.editDrop = marks.editDrop;
        resources.editWindow = marks.editWindow;
        resources.dropEdge = marks.dropEdge;
        resources.openLayers = marks.openLayers;
        resources.documentSelection = marks.documentSelection;
        rhi::FrameData frame;

        _atlas.beginFrame();
        std::uint32_t atlasGeneration = _atlas.generation();
        std::uint32_t rampGeneration = _ramps.generation();
        buildScene(root, window, scale, resources, _scene);
        if (atlasGeneration != _atlas.generation() || rampGeneration != _ramps.generation())
        {
            resources.preserveLayout = true;
            buildScene(root, window, scale, resources, _scene);
        }
        syncAtlas();
        syncRamps();
        groupAtlasPages();
        frame.instances = _scene.instances.data();
        frame.instanceCount = static_cast<std::uint32_t>(_scene.instances.size());
        frame.clips = _scene.clips.data();
        frame.clipCount = static_cast<std::uint32_t>(_scene.clips.size());
        frame.segments = _pageSegments.data();
        frame.segmentCount = static_cast<std::uint32_t>(_pageSegments.size());
        Color clear = _scene.clearColor;
        frame.clearColor[0] = clear.r * clear.a;
        frame.clearColor[1] = clear.g * clear.a;
        frame.clearColor[2] = clear.b * clear.a;
        frame.clearColor[3] = clear.a;
        frame.rampRows = _ramps.capacity();
        frame.atlasSlot = _atlasTextures.front().slot;
        frame.rampSlot = _rampTexture.slot;
        _text.endFrame();
        return _backend.render(frame);
    }
}
