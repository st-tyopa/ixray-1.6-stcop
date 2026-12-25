#pragma once
#include "ui_x/UIXDefs.h"
#include "../../xrScripts/script_export_space.h"
#include "../../xrScripts/script_space_forward.h"

class CUIXScaleBoxSlot;
class CUIXScaleBox;
class CUIXInventoryGrid;
class CUIXInventoryItem;
class CUIXHorizontalBox;
class CUIXHorizontalBoxSlot;
class CUIXVerticalBoxSlot;
class CUIXVerticalBox;
class CUIXSwitcherSlot;
class CUIXBorderSlot;
class CUIXCanvasSlot;
class CUIXSwitcher;
class CUIXTextBlock;
class CUIXCanvas;
class CUIXImage;
class CUIXWidget;
class CUIXBorder;

class CUIXElement
{
    static xr_atomic_u32 m_idGenerator;

    xr_string m_name;
    xr_rect_f m_layoutRect;
    FUIXLayoutTransform m_activeTransform;
public:
    // --- Constructors -----------------------------------------------
    CUIXElement(const shared_str& namePrefix);
    virtual ~CUIXElement();
    // ----------------------------------------------------------------
    // --- Control ----------------------------------------------------
    virtual void Draw() = 0;
    virtual void Rebuild() = 0;
    // Entry point for parent-driven layout: seeds the transform this element
    // was laid out with, then re-runs Rebuild(). Classes overriding Rebuild()
    // must add `using inherited::Rebuild;` so this overload stays visible.
    void Rebuild(const FUIXLayoutTransform& parentTransform) { m_activeTransform = parentTransform; Rebuild(); }
    // ----------------------------------------------------------------
    // --- Input ------------------------------------------------------
    virtual bool OnMouseMove(int dx, int dy) = 0;
    virtual bool OnKeyboardPressed(int key) = 0;
    // ----------------------------------------------------------------
    // --- Debug info -------------------------------------------------
#ifdef DEBUG_DRAW
    bool m_bDebugDrawPreviewFrame = true;
    virtual void RenderUIDebugNode();
    virtual void RenderUIDebugNodeChild() {}
    virtual void RenderUIDebugProperties();
    virtual void RenderUIDebugPreviewFrame(u32 m_bDebugDrawPreviewColor) {}
#endif
    // ----------------------------------------------------------------
    // --- Getters And Setters ----------------------------------------
    virtual void SetName(const shared_str& name) { m_name = name.c_str(); }
    const xr_string& GetName() const { return m_name; }

    // Position/size used to arrange this element within its container.
    void SetLayoutRect(const xr_rect_f& rect) { m_layoutRect = rect; }
    void SetLayoutRect(const float x1, const float y1, const float x2, const float y2) { m_layoutRect.set(x1, y1, x2, y2); }
    const xr_rect_f& GetLayoutRect() const { return m_layoutRect; }

    const FUIXLayoutTransform& GetActiveTransform() const { return m_activeTransform; }

    virtual xr_vector2f GetDesiredSize() { return xr_vector2f().set(0.0f, 0.0f); }
    // ----------------------------------------------------------------
    // --- Script Register --------------------------------------------
    DECLARE_SCRIPT_REGISTER_FUNCTION
    // ----------------------------------------------------------------
};

class CUIXWidgetSlot : public CUIXElement
{
    using inherited = CUIXElement;
protected:
    CUIXWidget* m_pParent;
    CUIXWidget* m_pWidget;
    
public:
    // --- Constructors -----------------------------------------------
    CUIXWidgetSlot(CUIXWidget* parent) : inherited("widget_slot"), m_pParent(parent), m_pWidget(nullptr) {}
    CUIXWidgetSlot(const shared_str& namePrefix, CUIXWidget* parent) : inherited(namePrefix), m_pParent(parent), m_pWidget(nullptr) {}
    ~CUIXWidgetSlot() override;
    // ----------------------------------------------------------------
    // --- Control ----------------------------------------------------
    using inherited::Rebuild;
    void Draw() override;
    void Rebuild() override;
    // ----------------------------------------------------------------
    // --- Input ------------------------------------------------------
    bool OnMouseMove(int dx, int dy) override;
    bool OnKeyboardPressed(int key) override;
    // ----------------------------------------------------------------
    // --- Debug info -------------------------------------------------
#ifdef DEBUG_DRAW
    void RenderUIDebugNodeChild() override;
    void RenderUIDebugPreviewFrame(u32 m_bDebugDrawPreviewColor) override;
#endif
    // ----------------------------------------------------------------
    // --- Casting ----------------------------------------------------
    virtual CUIXWidgetSlot*         ui_x_cast_widget_slot()         { return this; }
    virtual CUIXCanvasSlot*         ui_x_cast_canvas_slot()         { return nullptr; }
    virtual CUIXBorderSlot*         ui_x_cast_border_slot()         { return nullptr; }
    virtual CUIXSwitcherSlot*       ui_x_cast_switcher_slot()       { return nullptr; }
    virtual CUIXVerticalBoxSlot*    ui_x_cast_vertical_box_slot()   { return nullptr; }
    virtual CUIXHorizontalBoxSlot*  ui_x_cast_horizontal_box_slot() { return nullptr; }
    virtual CUIXScaleBoxSlot*       ui_x_cast_scale_box_slot()      { return nullptr; }
    // ----------------------------------------------------------------
    // --- Getters And Setters ----------------------------------------
    void            SetWidget       (CUIXWidget* widget);
    CUIXWidget*     GetWidget       () const { return m_pWidget; }
    
    CUIXWidget*     GetParent       () const { return m_pParent; }
    
    xr_vector2f GetDesiredSize() override;
    // ----------------------------------------------------------------
    // --- Script Register --------------------------------------------
    DECLARE_SCRIPT_REGISTER_FUNCTION
    // ----------------------------------------------------------------
};

// Minimal slot for CUIXWidget's own generic child list (see CUIXWidget::m_children) —
// no anchors/padding/fill, positioning is entirely up to whoever owns the children
// (today: Lua-declared UserWidget subclasses via CUIXWidgetWrapper).
class CUIXUserWidgetSlot : public CUIXWidgetSlot
{
    using inherited = CUIXWidgetSlot;
public:
    CUIXUserWidgetSlot(CUIXWidget* parent) : inherited("user_widget_slot", parent) {}
    ~CUIXUserWidgetSlot() override = default;
};

class CUIXWidget : public CUIXElement
{
    using inherited = CUIXElement;
    std::vector<luabind::functor<void>> m_mouseMoveCallbacks;
    std::vector<luabind::functor<void>> m_keyboardPressedCallbacks;
    std::vector<luabind::functor<void>> m_focusChangedCallbacks;
    xr_rect_f m_renderRect;
    // Generic child list backing AttachChild/DetachChild below. Real containers
    // (Canvas/HBox/VBox/Switcher/Border/ScaleBox) fully override AttachChild/DetachChild
    // with their own slot types and never touch this; it exists for widgets that have no
    // built-in layout semantics of their own (today: Lua UserWidget subclasses).
    xr_list<CUIXUserWidgetSlot*> m_children;
protected:
    CUIXWidgetSlot* m_pParentSlot;
    EUIXVisibility m_eVisibility;
    FUIXRenderTransform m_renderTransform;
public:
    // --- Constructors -----------------------------------------------
    CUIXWidget() : inherited("widget"), m_pParentSlot(nullptr), m_eVisibility(EUIXVisibility::NonHit){}
    CUIXWidget(const shared_str& namePrefix) : inherited(namePrefix), m_pParentSlot(nullptr),m_eVisibility(EUIXVisibility::NonHit){}
    ~CUIXWidget() override;
    // ----------------------------------------------------------------
    // --- Control ----------------------------------------------------
    using inherited::Rebuild;
    // Default: no children of its own to arrange, just resolves the render rect
    // (the actual on-screen draw location) from the layout rect + inherited transform.
    void Rebuild() override { SetRenderRect(GetActiveTransform().TransformRect(GetLayoutRect())); }
    // Default generic-child-list implementation (see m_children above); real
    // containers override this with their own slot type instead of calling it.
    virtual CUIXWidgetSlot* AttachChild(CUIXWidget* widget);
    // Removes and destroys the given direct child (its slot + subtree); returns
    // false if widget isn't a direct child of this container. Mirrors AttachChild.
    virtual bool DetachChild(CUIXWidget* widget);
    // Generic-child-list accessors/helpers (see m_children above).
    int GetChildCount() const { return (int)m_children.size(); }
    CUIXWidget* GetChildAt(int index) const;
    // Convenience so Lua-side Rebuild()/Draw() overrides never need to know about
    // FUIXLayoutTransform: rebuild/draw every generic child with this widget's own
    // active transform, exactly like a C++ container recursing into its slots.
    void RebuildChildren() { for (CUIXUserWidgetSlot* slot : m_children) slot->Rebuild(GetActiveTransform()); }
    void DrawChildren() { for (CUIXUserWidgetSlot* slot : m_children) slot->Draw(); }
    // ----------------------------------------------------------------
    // --- Input ------------------------------------------------------
    bool OnMouseMove(int dx, int dy) override;
    bool OnKeyboardPressed(int key) override;
    virtual void OnFocusChanged(bool bIsFocused);
    // ----------------------------------------------------------------
    // --- Debug info -------------------------------------------------
#ifdef DEBUG_DRAW
    void RenderUIDebugProperties() override;
#endif
    // ----------------------------------------------------------------
    // --- Casting ----------------------------------------------------
    virtual CUIXWidget*         ui_x_cast_widget()          { return this; }
    virtual CUIXBorder*         ui_x_cast_border()          { return nullptr; }
    virtual CUIXImage*          ui_x_cast_image()           { return nullptr; }
    virtual CUIXTextBlock*      ui_x_cast_text()            { return nullptr; }
    virtual CUIXCanvas*         ui_x_cast_canvas()          { return nullptr; } 
    virtual CUIXSwitcher*       ui_x_cast_switcher()        { return nullptr; }
    virtual CUIXVerticalBox*    ui_x_cast_vertical_box()    { return nullptr; }
    virtual CUIXHorizontalBox*  ui_x_cast_horizontal_box()  { return nullptr; }
    virtual CUIXInventoryGrid*  ui_x_cast_inventory_grid()  { return nullptr; }
    virtual CUIXInventoryItem*  ui_x_cast_inventory_item()  { return nullptr; }
    virtual CUIXScaleBox*       ui_x_cast_scale_box()       { return nullptr; }
    // ----------------------------------------------------------------
    // --- Getters And Setters ----------------------------------------
    void SetName(const shared_str& name) override;

    // Actual on-screen draw location; consumed by Draw()/hit-testing/debug overlay.
    void SetRenderRect(const xr_rect_f& rect) { m_renderRect = rect; }
    const xr_rect_f& GetRenderRect() const { return m_renderRect; }

    void SetParentSlot(CUIXWidgetSlot* parentSlot) { m_pParentSlot = parentSlot; }
    CUIXWidgetSlot* GetParentSlot() const { return m_pParentSlot; }
    
    void SetVisibility(EUIXVisibility visibility) { m_eVisibility = visibility; }
    EUIXVisibility GetVisibility() const { return m_eVisibility; }

    void SetRenderTransform(const FUIXRenderTransform& renderTransform) { m_renderTransform = renderTransform; }
    const FUIXRenderTransform& GetRenderTransform() const { return m_renderTransform; }
    // ----------------------------------------------------------------
    // --- Script Register --------------------------------------------
    void BindMouseMoveCallback(const luabind::functor<void>& func);
    void BindKeyboardPressedCallback(const luabind::functor<void>& func);
    void BindFocusChangedCallback(const luabind::functor<void>& func);
    DECLARE_SCRIPT_REGISTER_FUNCTION
    // ----------------------------------------------------------------
};

