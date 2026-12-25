#include "stdafx.h"
#include "CUIXScaleBox.h"


void CUIXScaleBoxSlot::Rebuild()
{
    SetLayoutRect(m_pParent->GetLayoutRect());
    CUIXWidgetSlot::Rebuild();
}

#ifdef DEBUG_DRAW
void CUIXScaleBoxSlot::RenderUIDebugProperties()
{
    CUIXWidgetSlot::RenderUIDebugProperties();
}
#endif

void CUIXScaleBoxSlot::script_register(lua_State *L)
{
    using namespace luabind;

    module(L)
    [
        class_<CUIXScaleBoxSlot, CUIXWidgetSlot>("CUIXScaleBoxSlot")
    ];
}

CUIXScaleBox::~CUIXScaleBox()
{
    xr_delete(m_pSlot);
}

void CUIXScaleBox::Draw()
{
    if (m_pSlot)
    {
        m_pSlot->Draw();
    }
}

void CUIXScaleBox::Rebuild()
{
    inherited::Rebuild();
    if (m_pSlot)
    {
        // TODO(adaptive-scale): this is the intended extension point for a real
        // CUIXScaleBox. Once design-resolution scaling is implemented, compute a
        // new FUIXLayoutTransform (design size -> actual size) here and pass that
        // to the slot instead of GetActiveTransform() unchanged. Until then this
        // is a transparent pass-through container (identity scale).
        m_pSlot->Rebuild(GetActiveTransform());
    }
}

CUIXWidgetSlot* CUIXScaleBox::AttachChild(CUIXWidget* widget)
{
    if (m_pSlot != nullptr)
    {
        return nullptr;
    }
    m_pSlot = new CUIXScaleBoxSlot(this);
    m_pSlot->SetWidget(widget);
    return m_pSlot;
}

bool CUIXScaleBox::DetachChild(CUIXWidget* widget)
{
    if (m_pSlot != nullptr && m_pSlot->GetWidget() == widget)
    {
        xr_delete(m_pSlot);
        return true;
    }
    return false;
}

xr_vector2f CUIXScaleBox::GetDesiredSize()
{
    if (m_pSlot != nullptr)
    {
        return m_pSlot->GetDesiredSize();
    }
    return CUIXWidget::GetDesiredSize();
}

#ifdef DEBUG_DRAW
void CUIXScaleBox::RenderUIDebugNodeChild()
{
    if (m_pSlot)
    {
        m_pSlot->RenderUIDebugNode();
    }
}
#endif

void CUIXScaleBox::script_register(lua_State *L)
{
    using namespace luabind;

    module(L)
    [
        class_<CUIXScaleBox, CUIXWidget>("CUIXScaleBox")
    ];
}
