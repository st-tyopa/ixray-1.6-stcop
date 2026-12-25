#pragma once
#include "../xrCore/FormatParsers/XML/xrXMLParser.h"
#include "ui_x/UIXDefs.h"

class CUIXInventoryGrid;
class CUIXBrush;
class CUIXHorizontalBox;
class CUIXVerticalBox;
class CUIXSwitcher;
class CUIXScaleBox;
class CUIXBorder;
class CUIXTextBlock;
class CUIXml;
class CUIXWidget;
class CUIXImage;
class CUIXCanvas;

class CUIXHelper
{
public:
    CUIXHelper() = default;
    ~CUIXHelper() = default;

    static CUIXWidget* CreateWidget(CUIXml& xml, string_path path, const shared_str& prefix);

    static CUIXCanvas* CreateCanvas(CUIXml& xml, XML_NODE* canvasNode, const shared_str& prefix);

    static CUIXInventoryGrid* CreateInventoryGrid(CUIXml& xml, XML_NODE* gridNode, const shared_str& prefix);

    static CUIXImage* CreateImage(CUIXml& xml, XML_NODE* imageNode, const shared_str& prefix);

    static CUIXTextBlock* CreateTextBlock(CUIXml& xml, XML_NODE* textNode, const shared_str& prefix);

    static CUIXBorder* CreateBorder(CUIXml& xml, XML_NODE* borderNode, const shared_str& prefix);

    static CUIXSwitcher* CreateSwitcher(CUIXml& xml, XML_NODE* switcherNode, const shared_str& prefix);

    static CUIXVerticalBox* CreateVerticalBox(CUIXml& xml, XML_NODE* boxNode, const shared_str& prefix);

    static CUIXHorizontalBox* CreateHorizontalBox(CUIXml& xml, XML_NODE* boxNode, const shared_str& prefix);

    static CUIXScaleBox* CreateScaleBox(CUIXml& xml, XML_NODE* scaleBoxNode, const shared_str& prefix);

    // Instantiates a mod-authored Lua "class ... (CUIXWidget)" by name (the "class"
    // attribute), attaches its <user_widget_slot> children, and forwards any other
    // attributes to an optional Lua-side Init(attrs) hook.
    static CUIXWidget* CreateUserWidget(CUIXml& xml, XML_NODE* userWidgetNode, const shared_str& prefix);

    static CUIXBrush* CreateBrush(CUIXml& xml, const shared_str& nodeName);

    // Shared by CreateBorder/CreateVerticalBox/CreateHorizontalBox: reads uniform
    // padding "p" (defaultUniform if absent), then lets pl/pt/pr/pb override per side.
    static xr_rect_f ReadPadding(CUIXml& xml, XML_NODE* node, float defaultUniform);
};
