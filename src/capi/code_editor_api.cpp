#include "gran/capi/internal/bridge.hpp"
#include "gran/text/internal/piece_table.hpp"
#include "gran/ui/code_tokens.hpp"

gran_status gran_code_editor_set_folds(gran_app* app, const char* target, uint64_t version,
    const gran_code_fold* ranges, size_t count, int* applied)
{
    if (applied) *applied = 0;
    GRAN_CAPI_TRY
    gran::capi::checkApp(app);
    gran::capi::require(target && applied && (!count || ranges));
    auto& node = gran::app::requireNode(app->application, target);
    gran::capi::require(node.content.codeEditor);
    if (node.content.codeDocument.version(node.content.text) != version) return GRAN_OK;
    const auto lines = node.content.codeDocument.lines(node.content.text).lineCount();
    gran::capi::require(count < lines);
    std::vector<gran::ui::CodeFold> blocks;
    blocks.reserve(count);
    for (size_t i = 0; i < count; ++i) blocks.push_back({ranges[i].first_line, ranges[i].last_line});
    *applied = gran::ui::setCodeFolds(node, version, std::move(blocks));
    GRAN_CAPI_END
}

gran_status gran_code_editor_snapshot(gran_app* app, const char* target, uint64_t* version, char** text)
{
    if (text) *text = nullptr;
    if (version) *version = 0;
    GRAN_CAPI_TRY
    gran::capi::checkApp(app);
    gran::capi::require(target && version && text);
    auto snapshot = gran::ui::codeSnapshot(gran::app::requireNode(app->application, target));
    *text = gran::capi::copyString(snapshot.text);
    *version = snapshot.version;
    GRAN_CAPI_END
}

gran_status gran_code_editor_set_tokens(gran_app* app, const char* target, uint64_t version,
    const gran_code_token* tokens, size_t count, int* applied)
{
    if (applied) *applied = 0;
    GRAN_CAPI_TRY
    gran::capi::checkApp(app);
    gran::capi::require(target && applied && (!count || tokens));
    auto& node = gran::app::requireNode(app->application, target);
    gran::capi::require(node.content.codeEditor);
    if (node.content.codeDocument.version(node.content.text) != version) return GRAN_OK;
    gran::capi::require(count <= node.content.text.size());
    std::vector<gran::ui::CodeToken> values;
    values.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
        const auto& t = tokens[i];
        values.push_back({t.begin, t.end, {t.r, t.g, t.b, t.a}});
    }
    *applied = gran::ui::setCodeTokens(node, version, std::move(values));
    GRAN_CAPI_END
}
