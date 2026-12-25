#pragma once
#include "CUIXWidget.h"
#include <luabind/luabind.hpp>
#include <luabind/wrapper_base.hpp>

// Lets a mod-authored Lua "class ... (CUIXWidget)" override Rebuild()/Draw()/
// GetDesiredSize() with real virtual dispatch from C++ (see CUIXWidget::script_register).
// call_member<R>(this, "Name", args...) dispatches to the Lua override when the Lua
// class defines it, or falls back to the *_static function registered alongside it in
// script_register — no try/catch needed, luabind resolves this internally (mirrors
// xrGame/script_binder_object_wrapper.cpp, the same pattern used for object_binder).
class CUIXWidgetWrapper : public CUIXWidget, public luabind::wrap_base
{
    using inherited = CUIXWidget;
public:
    CUIXWidgetWrapper() : inherited() {}
    CUIXWidgetWrapper(const shared_str& namePrefix) : inherited(namePrefix) {}

    void Rebuild() override { luabind::call_member<void>(this, "Rebuild"); }
    static void Rebuild_static(CUIXWidget* self) { self->CUIXWidget::Rebuild(); self->RebuildChildren(); }

    void Draw() override { luabind::call_member<void>(this, "Draw"); }
    static void Draw_static(CUIXWidget* self) { self->DrawChildren(); }

    xr_vector2f GetDesiredSize() override { return luabind::call_member<xr_vector2f>(this, "GetDesiredSize"); }
    static xr_vector2f GetDesiredSize_static(CUIXElement* self) { return self->CUIXElement::GetDesiredSize(); }
};
