#include "editor_registration.h"

#include <editor.h>
#include <editor_view.h>
#include <editor_view_registry.h>

#include <memory>

#include "document.h"
#include "document_manager.h"
#include "editors/dependency_tree_editor_view.h"
#include "editors/exports_editor_view.h"
#include "editors/headers_editor_view.h"
#include "editors/imports_editor_view.h"
#include "editors/pe_editor.h"
#include "editors/relocations_editor_view.h"
#include "editors/sections_editor_view.h"

namespace {
bool isPeEditor(const Editor& editor) {
    return dynamic_cast<const PeEditor*>(&editor) != nullptr;
}
}  // namespace

void registerPeEditorViews() {
    DocumentManager::instance()->setEditorFactory([](Document& document) {
        return std::make_unique<PeEditor>(document);
    });
    EditorViewRegistry::instance()->add(
        {QStringLiteral("headers"), 10, isPeEditor, [](Editor& editor) {
             return std::make_unique<HeadersEditorView>(static_cast<PeEditor&>(editor));
         }});
    EditorViewRegistry::instance()->add(
        {QStringLiteral("sections"), 20, isPeEditor, [](Editor& editor) {
             return std::make_unique<SectionsEditorView>(static_cast<PeEditor&>(editor));
         }});
    EditorViewRegistry::instance()->add(
        {QStringLiteral("relocations"), 30, isPeEditor, [](Editor& editor) {
             return std::make_unique<RelocationsEditorView>(static_cast<PeEditor&>(editor));
         }});
    EditorViewRegistry::instance()->add(
        {QStringLiteral("imports"), 40, isPeEditor, [](Editor& editor) {
             return std::make_unique<ImportsEditorView>(static_cast<PeEditor&>(editor));
         }});
    EditorViewRegistry::instance()->add(
        {QStringLiteral("exports"), 50, isPeEditor, [](Editor& editor) {
             return std::make_unique<ExportsEditorView>(static_cast<PeEditor&>(editor));
         }});
    EditorViewRegistry::instance()->add(
        {QStringLiteral("dependency-tree"), 100, isPeEditor, [](Editor& editor) {
             return std::make_unique<DependencyTreeEditorView>(static_cast<PeEditor&>(editor));
         }});
}
