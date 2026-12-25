#include "stdafx.h"
#include "CUIXHelper.h"

#include <utility>

#include <luabind/luabind.hpp>

#include "CUIXBrush.h"
#include "xrUIXmlParser.h"
#include "../../xrScripts/script_engine.h"
#include "../xrEngine/string_table.h"
#include "ui_x/inventory/CUIXInventoryGrid.h"
#include "ui_x/panels/CUIXCanvas.h"
#include "ui_x/panels/CUIXHorizontalBox.h"
#include "ui_x/panels/CUIXScaleBox.h"
#include "ui_x/panels/CUIXSwitcher.h"
#include "ui_x/panels/CUIXVerticalBox.h"
#include "ui_x/widgets/CUIXBorder.h"
#include "ui_x/widgets/CUIXImage.h"
#include "ui_x/widgets/CUIXTextBlock.h"

namespace
{
    using TCreateWidgetFn = CUIXWidget* (*)(CUIXml&, XML_NODE*, const shared_str&);

    // Every widget tag CUIXHelper::CreateWidget can instantiate lives here, in one
    // place, so adding a new widget type can't silently be forgotten in a switch.
    const std::pair<const char*, TCreateWidgetFn> kWidgetFactories[] = {
        { "canvas",         [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateCanvas(xml, n, p); } },
        { "image",          [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateImage(xml, n, p); } },
        { "text",           [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateTextBlock(xml, n, p); } },
        { "border",         [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateBorder(xml, n, p); } },
        { "switcher",       [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateSwitcher(xml, n, p); } },
        { "vertical_box",   [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateVerticalBox(xml, n, p); } },
        { "horizontal_box", [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateHorizontalBox(xml, n, p); } },
        { "inventory_grid", [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateInventoryGrid(xml, n, p); } },
        { "scale_box",      [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateScaleBox(xml, n, p); } },
        { "user_widget",    [](CUIXml& xml, XML_NODE* n, const shared_str& p) -> CUIXWidget* { return CUIXHelper::CreateUserWidget(xml, n, p); } },
    };
}

CUIXWidget* CUIXHelper::CreateWidget(CUIXml& xml, string_path path, const shared_str& prefix)
{
    if (XML_NODE* node = xml.NavigateToNode(path, 0))
    {
        xml.SetLocalRoot(node);
        const xr_string widgetId = xml.ReadAttrib(node, "id", "_");
        const xr_string nodeName = node->Value();
        CUIXWidget* widget = nullptr;
        for (const auto& factory : kWidgetFactories)
        {
            if (nodeName == factory.first)
            {
                widget = factory.second(xml, node, prefix);
                break;
            }
        }

        if (widget && widgetId != "_")
        {
            if (prefix.size() > 0)
            {
                string64 buf;
                xr_sprintf(buf, "%s:%s", prefix.c_str(), widgetId.c_str());
                widget->SetName(buf);   
            }
            else
            {
                widget->SetName(widgetId.c_str());
            }
        }
        return widget;
    }
    return nullptr;
}

CUIXCanvas* CUIXHelper::CreateCanvas(CUIXml& xml, XML_NODE* canvasNode, const shared_str& prefix)
{
    //
    CUIXCanvas* canvas = new CUIXCanvas();
    const int slotCount = xml.GetNodesNum(canvasNode, "canvas_slot");
    for (int i = 0; i < slotCount; i++)
    {
        // read child widget
        xml.SetLocalRoot(canvasNode);
        XML_NODE* slotNode = xml.NavigateToNode("canvas_slot", i);
        if (slotNode == nullptr || slotNode->FirstChild() == nullptr)
        {
            continue;
        }

        xml.SetLocalRoot(slotNode);
        CUIXWidget* widget = CreateWidget(xml, xr_strdup(slotNode->FirstChild()->Value()), prefix);
        if (widget == nullptr)
        {
            continue;
        }
        
        // setup canvas slot 
        xml.SetLocalRoot(slotNode);
        CUIXCanvasSlot* slot = canvas->AttachChild(widget)->ui_x_cast_canvas_slot();
        
        xr_vector2f slotSize;
        slotSize.x = xml.ReadAttribFlt(xml.GetLocalRoot(), "w", 64.0f);
        slotSize.y = xml.ReadAttribFlt(xml.GetLocalRoot(), "h", 64.0f);
        slot->SetSize(slotSize, false);
        
        xr_vector2f slotPosition;
        slotPosition.x = xml.ReadAttribFlt(xml.GetLocalRoot(), "x", 0.0f);
        slotPosition.y = xml.ReadAttribFlt(xml.GetLocalRoot(), "y", 0.0f);
        slot->SetPosition(slotPosition, false);

        xr_vector2f slotAlignment;
        slotAlignment.x = xml.ReadAttribFlt(xml.GetLocalRoot(), "ax", 0.0f);
        slotAlignment.y = xml.ReadAttribFlt(xml.GetLocalRoot(), "ay", 0.0f);
        slot->SetAlignment(slotAlignment, false);

        const xr_string anchor = xml.ReadAttrib(xml.GetLocalRoot(), "anchor", "lt");
        
        if (anchor == "lt")      { slot->SetAnchor(EUIXAnchor::ltAnchor, false); }
        else if (anchor == "lc") { slot->SetAnchor(EUIXAnchor::lcAnchor, false); }
        else if (anchor == "lb") { slot->SetAnchor(EUIXAnchor::lbAnchor, false); }
        else if (anchor == "ct") { slot->SetAnchor(EUIXAnchor::ctAnchor, false); }
        else if (anchor == "cc") { slot->SetAnchor(EUIXAnchor::ccAnchor, false); }
        else if (anchor == "cb") { slot->SetAnchor(EUIXAnchor::cbAnchor, false); }
        else if (anchor == "rt") { slot->SetAnchor(EUIXAnchor::rtAnchor, false); }
        else if (anchor == "rc") { slot->SetAnchor(EUIXAnchor::rcAnchor, false); }
        else if (anchor == "rb") { slot->SetAnchor(EUIXAnchor::rbAnchor, false); }
        else if (anchor == "ft") { slot->SetAnchor(EUIXAnchor::ftAnchor, false); }
        else if (anchor == "fc") { slot->SetAnchor(EUIXAnchor::fcAnchor, false); }
        else if (anchor == "fb") { slot->SetAnchor(EUIXAnchor::fbAnchor, false); }
        else if (anchor == "lf") { slot->SetAnchor(EUIXAnchor::lfAnchor, false); }
        else if (anchor == "cf") { slot->SetAnchor(EUIXAnchor::cfAnchor, false); }
        else if (anchor == "rf") { slot->SetAnchor(EUIXAnchor::rfAnchor, false); }
        else if (anchor == "ff") { slot->SetAnchor(EUIXAnchor::ffAnchor, false); }

        //slot->Rebuild();

        xml.SetLocalRoot(canvasNode);
    }
    
    return canvas;
}

CUIXInventoryGrid* CUIXHelper::CreateInventoryGrid(CUIXml& xml, XML_NODE* gridNode, const shared_str& prefix)
{
    CUIXInventoryGrid* inventoryGrid = new CUIXInventoryGrid();
    inventoryGrid->SetGridBrush(CreateBrush(xml, "brush"));

    xr_vector2i gridSize;
    gridSize.x = xml.ReadAttribInt(gridNode, "grid_w", 1);
    gridSize.y = xml.ReadAttribInt(gridNode, "grid_h", 1);
    inventoryGrid->SetGridSize(gridSize);

    xr_vector2f cellSize;
    cellSize.x = xml.ReadAttribFlt(gridNode, "cell_w", 32.0f);
    cellSize.y = xml.ReadAttribFlt(gridNode, "cell_h", 32.0f);
    inventoryGrid->SetCellSize(cellSize);
    
    return inventoryGrid;
}

CUIXImage* CUIXHelper::CreateImage(CUIXml& xml, XML_NODE* imageNode, const shared_str& prefix)
{
    return new CUIXImage(CreateBrush(xml, "brush"));
}

CUIXTextBlock* CUIXHelper::CreateTextBlock(CUIXml& xml, XML_NODE* textNode, const shared_str& prefix)
{
    CUIXTextBlock* textBlock = new CUIXTextBlock();
    if (XML_NODE* node = xml.NavigateToNode("brush", 0))
    {
        xr_string tint = xml.ReadAttrib(node, "tint", "0xFFFFFFFF");
        if (tint == "0xFFFFFFFF")
        {
            const u8 tint_a = (u8)xml.ReadAttribInt(node, "a", 255);
            const u8 tint_r = (u8)xml.ReadAttribInt(node, "r", 255);
            const u8 tint_g = (u8)xml.ReadAttribInt(node, "g", 255);
            const u8 tint_b = (u8)xml.ReadAttribInt(node, "b", 255);
            textBlock->SetColor(tint_a, tint_r, tint_g, tint_b);   
        }
        else
        {
            textBlock->SetColor((u32)strtoul(tint.c_str(), nullptr, 16));
        }
    }
    if (XML_NODE* node = xml.NavigateToNode("content", 0))
    {        
        xr_string fontName = xml.ReadAttrib(node, "fnt", "ui_font_letterica16_russian");
        textBlock->SetFont(g_FontManager->GetFont(fontName.c_str(), 0));

        xr_string text = xml.Read(node, "");
        textBlock->SetText(text.c_str());
    }
    return textBlock;
}

CUIXBorder* CUIXHelper::CreateBorder(CUIXml& xml, XML_NODE* borderNode, const shared_str& prefix)
{
    CUIXBorder* border = new CUIXBorder(CreateBrush(xml, "brush"));

    if (XML_NODE* slotNode = xml.NavigateToNode("border_slot", 0))
    {
        if (slotNode->FirstChild() == nullptr)
        {
            return border;
        }
        xml.SetLocalRoot(slotNode);
        if (CUIXWidget* widget = CreateWidget(xml, xr_strdup(slotNode->FirstChild()->Value()), prefix))
        {
            // setup slot 
            xml.SetLocalRoot(slotNode);
            CUIXBorderSlot* slot = border->AttachChild(widget)->ui_x_cast_border_slot();

            slot->SetPadding(ReadPadding(xml, xml.GetLocalRoot(), 2.0f));

            //slot->Rebuild();

            xml.SetLocalRoot(borderNode);   
        }
    }
    
    return border;
}

CUIXSwitcher* CUIXHelper::CreateSwitcher(CUIXml& xml, XML_NODE* switcherNode, const shared_str& prefix)
{
    CUIXSwitcher* switcher = new CUIXSwitcher();
    const int slotCount = xml.GetNodesNum(switcherNode, "switcher_slot");
    for (int i = 0; i < slotCount; i++)
    {
        // read child widget
        xml.SetLocalRoot(switcherNode);
        XML_NODE* slotNode = xml.NavigateToNode("switcher_slot", i);
        if (slotNode == nullptr || slotNode->FirstChild() == nullptr)
        {
            continue;
        }
        xml.SetLocalRoot(slotNode);
        CUIXWidget* widget = CreateWidget(xml, xr_strdup(slotNode->FirstChild()->Value()), prefix);
        if (widget == nullptr)
        {
            continue;
        }
        // setup canvas slot 
        xml.SetLocalRoot(slotNode);
        CUIXSwitcherSlot* slot = switcher->AttachChild(widget)->ui_x_cast_switcher_slot();
        slot->Rebuild();
        
        xml.SetLocalRoot(switcherNode);
    }

    return switcher;
}

CUIXVerticalBox* CUIXHelper::CreateVerticalBox(CUIXml& xml, XML_NODE* boxNode, const shared_str& prefix)
{
    CUIXVerticalBox* verticalBox = new CUIXVerticalBox();
    const int slotCount = xml.GetNodesNum(boxNode, "vert_box_slot");
    for (int i = 0; i < slotCount; i++)
    {
        // read child widget
        xml.SetLocalRoot(boxNode);
        XML_NODE* slotNode = xml.NavigateToNode("vert_box_slot", i);
        if (slotNode == nullptr || slotNode->FirstChild() == nullptr)
        {
            continue;
        }
        xml.SetLocalRoot(slotNode);
        CUIXWidget* widget = CreateWidget(xml, xr_strdup(slotNode->FirstChild()->Value()), prefix);
        if (widget == nullptr)
        {
            continue;
        }
        // setup canvas slot 
        xml.SetLocalRoot(slotNode);
        CUIXVerticalBoxSlot* slot = verticalBox->AttachChild(widget)->ui_x_cast_vertical_box_slot();

        const bool fillSpace = xml.ReadAttribBool(xml.GetLocalRoot(), "f", false);
        slot->SetFillSpace(fillSpace);

        const float fillWeight = xml.ReadAttribFlt(xml.GetLocalRoot(), "fw", 1.0f);
        slot->SetFillWeight(fillWeight);

        slot->SetPadding(ReadPadding(xml, xml.GetLocalRoot(), 0.0f));

        //slot->Rebuild();
        xml.SetLocalRoot(boxNode);
    }
    return verticalBox;
}

CUIXHorizontalBox* CUIXHelper::CreateHorizontalBox(CUIXml& xml, XML_NODE* boxNode, const shared_str& prefix)
{
    
    CUIXHorizontalBox* horizontalBox = new CUIXHorizontalBox();
    const int slotCount = xml.GetNodesNum(boxNode, "horz_box_slot");
    for (int i = 0; i < slotCount; i++)
    {
        // read child widget
        xml.SetLocalRoot(boxNode);
        XML_NODE* slotNode = xml.NavigateToNode("horz_box_slot", i);
        if (slotNode == nullptr || slotNode->FirstChild() == nullptr)
        {
            continue;
        }
        xml.SetLocalRoot(slotNode);
        CUIXWidget* widget = CreateWidget(xml, xr_strdup(slotNode->FirstChild()->Value()), prefix);
        if (widget == nullptr)
        {
            continue;
        }
        // setup canvas slot 
        xml.SetLocalRoot(slotNode);
        CUIXHorizontalBoxSlot* slot = horizontalBox->AttachChild(widget)->ui_x_cast_horizontal_box_slot();

        const bool fillSpace = xml.ReadAttribBool(xml.GetLocalRoot(), "f", false);
        slot->SetFillSpace(fillSpace);

        const float fillWeight = xml.ReadAttribFlt(xml.GetLocalRoot(), "fw", 1.0f);
        slot->SetFillWeight(fillWeight);

        slot->SetPadding(ReadPadding(xml, xml.GetLocalRoot(), 0.0f));

        xml.SetLocalRoot(boxNode);
    }
    return horizontalBox;
}

CUIXBrush* CUIXHelper::CreateBrush(CUIXml& xml, const shared_str& nodeName)
{
    XML_NODE* node = xml.NavigateToNode(nodeName.c_str(), 0);
    if (node == nullptr)
    {
        return new CUIXBrush();
    }
    const shared_str textureName = xml.ReadAttrib(node, "tx", UI_X_DEFAULT_TEXTURE_NAME);
    const shared_str shaderName = xml.ReadAttrib(node, "sh", UI_X_DEFAULT_SHADER_NAME);
    const xr_string dtAttr = xml.ReadAttrib(node, "dt", "image");
    
    EUIXDrawType drawType = EUIXDrawType::image;
    if (dtAttr == "box")
    {
        drawType = EUIXDrawType::box;
    }
    else if (dtAttr == "border")
    {
        drawType = EUIXDrawType::border;
    }
    else if (dtAttr == "none")
    {
        drawType = EUIXDrawType::none;
    }
        
    CUIXBrush* brush = new CUIXBrush(textureName, shaderName, drawType);

    xr_string tint = xml.ReadAttrib(node, "tint", "0xFFFFFFFF");
    if (tint == "0xFFFFFFFF")
    {
        const u8 tint_a = (u8)xml.ReadAttribInt(node, "a", 255);
        const u8 tint_r = (u8)xml.ReadAttribInt(node, "r", 255);
        const u8 tint_g = (u8)xml.ReadAttribInt(node, "g", 255);
        const u8 tint_b = (u8)xml.ReadAttribInt(node, "b", 255);
        brush->SetTint(tint_a, tint_r, tint_g, tint_b);   
    }
    else
    {
        brush->SetTint((u32)strtoul(tint.c_str(), nullptr, 16));
    }
        
    if (drawType == EUIXDrawType::image)
    {
        const xr_string tile = xml.ReadAttrib(node, "tile", "none");
        EUIXTiling tiling = EUIXTiling::none;
        if (tile == "vert")
        {
            tiling = EUIXTiling::vertical;
        }
        else if (tile == "horz")
        {
            tiling = EUIXTiling::horizontal;
        }
        else if (tile == "both")
        {
            tiling = EUIXTiling::both;
        }
        brush->SetTile(tiling);
    }

    return brush;
}

CUIXScaleBox* CUIXHelper::CreateScaleBox(CUIXml& xml, XML_NODE* scaleBoxNode, const shared_str& prefix)
{
    CUIXScaleBox* scaleBox = new CUIXScaleBox();

    if (XML_NODE* slotNode = xml.NavigateToNode("scale_box_slot", 0))
    {
        if (slotNode->FirstChild() == nullptr)
        {
            return scaleBox;
        }
        xml.SetLocalRoot(slotNode);
        if (CUIXWidget* widget = CreateWidget(xml, xr_strdup(slotNode->FirstChild()->Value()), prefix))
        {
            scaleBox->AttachChild(widget);
            xml.SetLocalRoot(scaleBoxNode);
        }
    }

    return scaleBox;
}

CUIXWidget* CUIXHelper::CreateUserWidget(CUIXml& xml, XML_NODE* userWidgetNode, const shared_str& prefix)
{
    const xr_string className = xml.ReadAttrib(userWidgetNode, "class", "");
    if (className.empty())
    {
        Msg("! CUIXHelper: <user_widget> without a 'class' attribute");
        return nullptr;
    }

    lua_State* L = g_pScriptEngine->lua();
    luabind::object classTable = luabind::get_globals(L)[className.c_str()];

    CUIXWidget* widget = nullptr;
    luabind::object instance;
    try
    {
        instance = classTable();
        widget = luabind::object_cast<CUIXWidget*>(instance);
    }
    catch (...)
    {
        widget = nullptr;
    }
    if (widget == nullptr)
    {
        Msg("! CUIXHelper: <user_widget class=\"%s\"> - class not registered or not a CUIXWidget descendant", className.c_str());
        return nullptr;
    }

    // Children: 0 or more <user_widget_slot>, same defensive local-root-reset pattern
    // used by every other container in this file.
    const int slotCount = xml.GetNodesNum(userWidgetNode, "user_widget_slot");
    for (int i = 0; i < slotCount; i++)
    {
        xml.SetLocalRoot(userWidgetNode);
        XML_NODE* slotNode = xml.NavigateToNode("user_widget_slot", i);
        if (slotNode == nullptr || slotNode->FirstChild() == nullptr)
        {
            continue;
        }
        xml.SetLocalRoot(slotNode);
        if (CUIXWidget* child = CreateWidget(xml, xr_strdup(slotNode->FirstChild()->Value()), prefix))
        {
            widget->AttachChild(child);
        }
    }
    xml.SetLocalRoot(userWidgetNode);

    // Forward any attributes besides class/id to an optional Lua-side Init(attrs) hook.
    luabind::object attrs = luabind::newtable(L);
    bool hasAttrs = false;
    for (const tinyxml2::XMLAttribute* attr = userWidgetNode->ToElement()->FirstAttribute(); attr != nullptr; attr = attr->Next())
    {
        if (xr_strcmp(attr->Name(), "class") == 0 || xr_strcmp(attr->Name(), "id") == 0)
        {
            continue;
        }
        attrs[attr->Name()] = attr->Value();
        hasAttrs = true;
    }
    if (hasAttrs)
    {
        luabind::object initFn = instance["Init"];
        if (initFn.type() == LUA_TFUNCTION)
        {
            try
            {
                initFn(instance, attrs);
            }
            catch (...)
            {
                Msg("! CUIXHelper: <user_widget class=\"%s\">.Init() failed", className.c_str());
            }
        }
    }

    return widget;
}

xr_rect_f CUIXHelper::ReadPadding(CUIXml& xml, XML_NODE* node, float defaultUniform)
{
    const float padding = xml.ReadAttribFlt(node, "p", defaultUniform);
    xr_rect_f paddingRect;
    paddingRect.set(padding, padding, padding, padding);
    paddingRect.x1 = xml.ReadAttribFlt(node, "pl", paddingRect.x1);
    paddingRect.y1 = xml.ReadAttribFlt(node, "pt", paddingRect.y1);
    paddingRect.x2 = xml.ReadAttribFlt(node, "pr", paddingRect.x2);
    paddingRect.y2 = xml.ReadAttribFlt(node, "pb", paddingRect.y2);
    return paddingRect;
}
