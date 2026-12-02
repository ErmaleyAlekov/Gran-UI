#include "gran/platform/win32/internal/uia_element.hpp"

#include <utility>

namespace gran::platform::win32
{
    // Элемент рождается со ссылкой 1 (её получает тот, кто его создал) / The element is born with reference 1 (its creator gets it)
    UiaElement::UiaElement(std::shared_ptr<UiaHost> host, const ui::Node* node)
        : _host(std::move(host)), _node(node), _serial(0),
          _windowRoot(node != nullptr && _host->tree != nullptr && node == _host->tree->root)
    {
        if (_node != nullptr)
            _serial = _node->serial;
        _key = itemKeyOf(*_host, _node);
    }

    // Корень фрагментов отдаётся только элементом корня дерева, шаблоны — только поддерживающим узлом
    // The fragment root is given only by the tree root element, the patterns — only by a supporting node
    HRESULT STDMETHODCALLTYPE UiaElement::QueryInterface(REFIID riid, void** object)
    {
        if (object == nullptr)
            return E_POINTER;
        *object = nullptr;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IRawElementProviderSimple))
            *object = static_cast<IRawElementProviderSimple*>(this);
        else if (riid == __uuidof(IRawElementProviderFragment))
            *object = static_cast<IRawElementProviderFragment*>(this);
        else if (riid == __uuidof(IRawElementProviderFragmentRoot) && _host->tree != nullptr
            && _node == _host->tree->root)
            *object = static_cast<IRawElementProviderFragmentRoot*>(this);
        else
            *object = patternByIid(riid);
        if (*object == nullptr)
            return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }

    // Счётчик атомарный: клиенты UI Automation освобождают элементы из своих потоков
    // The counter is atomic: UI Automation clients release elements from their threads
    ULONG STDMETHODCALLTYPE UiaElement::AddRef()
    {
        return ++_references;
    }

    // Последняя ссылка удаляет объект / The last reference deletes the object
    ULONG STDMETHODCALLTYPE UiaElement::Release()
    {
        ULONG left = --_references;

        if (left == 0)
            delete this;
        return left;
    }

    // Узел ещё в дереве (окно не закрыто, узел не удалён и видим) / The node is still in the tree (the window is open, the node is not removed and visible)
    bool UiaElement::alive() const noexcept
    {
        if (_host->tree == nullptr)
            return false;
        // Узел разыменовывается только после contains: до этого адрес мог освободиться / The node is dereferenced only after contains: before it the address might have been freed
        if (a11y::contains(*_host->tree, _node) && _node->serial == _serial)
            return true;
        // Копию строки построили заново (прокрутка, перестройка окна строк) — та же запись, новый узел / The row copy was built anew (scrolling, rebuilding the row window) — the same record, a new node
        return rebind();
    }
}
