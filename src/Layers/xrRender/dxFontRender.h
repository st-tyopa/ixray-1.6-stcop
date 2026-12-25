#pragma once

#include "../../Include/xrRender/FontRender.h"

class dxFontRender : public IFontRender
{
	struct GamepadIcon
	{
		shared_str texture_name;
		shared_str file_name;
		Frect rect;
		Fvector2 pos;
		Fvector2 sz;
		ref_shader shader;
		u8 alpha;
	};
public:
	dxFontRender();
	virtual ~dxFontRender();

	virtual void Initialize(const char* cShader, const char* cTexture);
	virtual void OnRender(CGameFont& owner);

	virtual void CreateFontAtlas(u32 width, u32 height, const char* name, void* bitmap) override;
	virtual bool GetAtlasTexSize(u32& outW, u32& outH) const override;

	void ApplyShader() override;
	void StartText(u32 textLength) override;
	void PushGlyph(const Frect& pt, const Frect& uv, u32 color) override;
	void FlushText() override;

	void RenderBase(CGameFont& owner);
	void RenderIcon(GamepadIcon icon);

private:
	ref_shader				pShader;
	ref_geom				pGeom;
	ref_texture				pTexture;
	xr_vector<GamepadIcon> IconsToRender;

	u32						m_vOffset;
	u32						m_vertexCount;    
	FFontGlyphPoly2d*		m_pVertexes;
};