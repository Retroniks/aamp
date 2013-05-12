// ----------------------------------------------------------------
// File: ui_colorpicker.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/adt/propertyutil.h>
#include <framework/input/inputdrv.h>
#include <framework/graphics/raster/bitmap.h>
#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui.h>
#include "ui_colorpicker.h"

F_CLASS_REGISTER(FColorWidget);

// ----------------------------------------------------------------
// Function:	HSVToRGB
// Description: N/A
// ----------------------------------------------------------------
static FColor32 HSVToRGB(const vec3& HSV)
{
    fp32 R = FClamp01( FMath::Abs(HSV[0] * 6 - 3) - 1 );
    fp32 G = FClamp01( 2 - FMath::Abs(HSV[0] * 6 - 2) );
    fp32 B = FClamp01( 2 - FMath::Abs(HSV[0] * 6 - 4) );
    vec3 Hue(R, G, B);

	return ((Hue - vec3(1)) * HSV[1] + vec3(1)) * HSV[2];
}

// ----------------------------------------------------------------
// Function:	RGBToHSV
// Description: N/A
// ----------------------------------------------------------------
static vec3 RGBToHSV(const FColor32& Color)
{ 
	vec3 HSV;
	fp32 R = Color.GetRf();
	fp32 G = Color.GetGf();
	fp32 B = Color.GetBf();
	fp32 Min = FMin(R, G, B);
	fp32 Max = FMax(R, G, B);
	fp32 Chroma = Max - Min;

	if (Chroma > 0.0f)
	{
		if (R == Max)
		{
			HSV[0] = (G - B) / Chroma; // between yellow & magenta 

			if (HSV[0] < 0.0f) 
				HSV[0] += 6.0f;
		}
		else if (G == Max)
		{
			HSV[0] = 2 + (B - R) / Chroma; // between cyan & yellow 
		}
		else //if (B == Max)
		{
			HSV[0] = 4 + (R - G) / Chroma; // between magenta & cyan
		}

		HSV[0] *= 60.0f / 360.0f;
		HSV[1] = Chroma / Max;
	}
	else
	{
		HSV[0] = 0.0f;
		HSV[1] = 0.0f; 
	}

	HSV[2] = Max;

	return HSV;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FColorWidget
// Description: N/A
// ----------------------------------------------------------------
FColorWidget::FColorWidget()
{
	m_pUI = nullptr;
	m_Color = F_COLOR_WHITE;
	m_bPickable = true;

	m_EventHandler.Register("FColorWidget:OpenColorPicker", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OpenColorPicker>(this), true);
	m_EventHandler.Register("FColorWidget:OnCloseColorPicker", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnCloseColorPicker>(this));
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	Properties.GetValue("PICKABLE", m_bPickable);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FColorWidget::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	pCanvas->PaintRect(Rect, m_Color);
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	if (m_bPickable)
	{
		m_pUI = ArrangedWidget.GetUserInterface();
		m_pUI->InvokeEvent("FColorWidget:OpenColorPicker", GetThis(), nullptr);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OpenColorPicker
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::Event_OpenColorPicker(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	FSharedPtr<FColorPicker> ColorPicker = FClassFactory::Create<FColorPicker>();
	FSharedPtr<FCompoundWidget> Root = m_pUI->GetRootWidget();
	FSharedPtr<FLayerLayout> Layer = Root->FindChild("MainFrame.LayerLayout");

	ColorPicker->SetColor(m_Color);
	ColorPicker->OnColorChanged = FDelegate1<const FColor32&>::MemberConstruct<LThisClass, &LThisClass::OnColorChanged>(this);
	ColorPicker->Open(Layer, GetThis(), true);

	m_pUI->InvokeEvent("FColorWidget:OnCloseColorPicker", GetThis(), nullptr);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnCloseColorPicker
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::Event_OnCloseColorPicker(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	F_ASSERT(FSystem::ThreadGetCallingHandle() == m_pUI->GetThreadHandle());

	return true;
}

// ----------------------------------------------------------------
// Function:	OnColorChanged
// Description: N/A
// ----------------------------------------------------------------
void FColorWidget::OnColorChanged(const FColor32& Color)
{
	F_ASSERT(m_pUI);
	F_ASSERT(FSystem::ThreadGetCallingHandle() == m_pUI->GetThreadHandle());

	m_Color = Color;
	m_pUI->InvokeEvent("FColorWidget:OnColorChanged", GetThis(), nullptr);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FColorPickerHSVComponent
// Description: N/A
// ----------------------------------------------------------------
FColorPickerHSVComponent::FColorPickerHSVComponent()
{
	m_bPicking = false;

	m_Constants.Create(F_RENDER_BUFFER_CONSTANT, F_RENDER_USAGE_STATIC, sizeof(LProgramConstants));
	m_Attrib.SetBlendMode(F_RENDER_BLENDMODE_REPLACE);
	m_Attrib.SetProgramConstants(1, &m_Constants);

	SetHSV(vec3(0, 0, 0));
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FColorPickerHSVComponent::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Event = Properties.GetValue<FString>("CHANGEEVENT", "");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FColorPickerHSVComponent::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	FCanvasRect RectUV = FCanvasRect::SizeConstruct(1, 1);
	pCanvas->PaintComplex(Rect, RectUV, &m_Attrib);

	ivec2 PickPosition = Rect.GetTopLeftPosition() + ivec2(m_HSVCoordinate * vec2(Rect.GetDimensions()));

	FCanvasRect PickerRect = FCanvasRect::SizeConstruct(PickPosition - ivec2(4, 4), ivec2(8, 8));
	pCanvas->PaintRect(PickerRect, F_COLOR_GREY);
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FColorPickerHSVComponent::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState& InputState, int Button)
{
	const FCanvasRect& Rect = ArrangedWidget.GetRect();

	ivec2 MousePosition = InputState.GetMousePosition();
	
	m_bPicking = true;
	m_HSVCoordinate = vec2(MousePosition - Rect.GetTopLeftPosition()) / vec2(Rect.GetDimensions());

	ArrangedWidget.GetUserInterface()->LockFocus(GetThis());
	ArrangedWidget.InvokeEvent(m_Event, NULL);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description: N/A
// ----------------------------------------------------------------
bool FColorPickerHSVComponent::OnMouseRelease(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	m_bPicking = false;

	ArrangedWidget.GetUserInterface()->UnlockFocus(GetThis());

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description: N/A
// ----------------------------------------------------------------
bool FColorPickerHSVComponent::OnMouseMove(const FArrangedWidget& ArrangedWidget, const FInputState& InputState)
{
	if (m_bPicking)
	{
		const FCanvasRect& Rect = ArrangedWidget.GetRect();

		ivec2 MousePosition = InputState.GetMousePosition();
		MousePosition = MousePosition.Clamp(Rect.GetTopLeftPosition(), Rect.GetBottomRightPosition());
		
		m_HSVCoordinate = vec2(MousePosition - Rect.GetTopLeftPosition()) / vec2(Rect.GetDimensions());

		ArrangedWidget.InvokeEvent(m_Event, NULL);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	SetHSV
// Description: N/A
// ----------------------------------------------------------------
void FColorPickerHSVComponent::SetHSV(const vec3& HSV)
{
	LProgramConstants Constants;
	Constants.m_HSV = HSV;
	m_Constants.Update(F_RENDER_LOCALDATA_NEED_COPY, &Constants);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FColorPickerHComponent);

// ----------------------------------------------------------------
// Function:	FColorPickerHComponent
// Description: N/A
// ----------------------------------------------------------------
FColorPickerHComponent::FColorPickerHComponent()
{
	m_Attrib.SetProgram("gui_colorpicker", 1);
}

// ----------------------------------------------------------------
// Function:	SetHSV
// Description: N/A
// ----------------------------------------------------------------
void FColorPickerHComponent::SetHSV(const vec3& HSV)
{
	FColorPickerHSVComponent::SetHSV(HSV);

	m_HSVCoordinate.y = 1.0f - HSV[0];
}

// ----------------------------------------------------------------
// Function:	GetH
// Description: N/A
// ----------------------------------------------------------------
fp32 FColorPickerHComponent::GetH() const
{
	return 1.0f - m_HSVCoordinate.y;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FColorPickerSVComponent);

// ----------------------------------------------------------------
// Function:	FColorPickerSVComponent
// Description: N/A
// ----------------------------------------------------------------
FColorPickerSVComponent::FColorPickerSVComponent()
{
	m_Attrib.SetProgram("gui_colorpicker", 0);
}

// ----------------------------------------------------------------
// Function:	SetHSV
// Description: N/A
// ----------------------------------------------------------------
void FColorPickerSVComponent::SetHSV(const vec3& HSV)
{
	FColorPickerHSVComponent::SetHSV(HSV);

	m_HSVCoordinate.x = HSV[1];
	m_HSVCoordinate.y = 1.0f - HSV[2];
}

// ----------------------------------------------------------------
// Function:	GetSV
// Description: N/A
// ----------------------------------------------------------------
vec2 FColorPickerSVComponent::GetSV() const
{
	return vec2(m_HSVCoordinate.x, 1.0f - m_HSVCoordinate.y);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

F_CLASS_REGISTER(FColorPicker);

// ----------------------------------------------------------------
// Function:	FColorPicker
// Description: N/A
// ----------------------------------------------------------------
FColorPicker::FColorPicker()
{
	SetChild( CreateFromFile("d:/code/jmbtech2/source/code/framework/ui/extended/ui_colorpicker.ui") );

	m_PickerH = FindChild("FColorPicker.H");
	m_PickerSV = FindChild("FColorPicker.SV");
	m_TextBoxR = FindChild("FColorPicker.R.TextBox");
	m_TextBoxG = FindChild("FColorPicker.G.TextBox");
	m_TextBoxB = FindChild("FColorPicker.B.TextBox");
	m_TextBoxHex = FindChild("FColorPicker.Hex.TextBox");
	m_ColorWidget = FindChild("FColorPicker.Color");

	m_EventHandler.Register("FColorPicker:OnChangeH", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeH>(this));
	m_EventHandler.Register("FColorPicker:OnChangeSV", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeSV>(this));
	m_EventHandler.Register("FColorPicker:OnChangeR", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeR>(this));
	m_EventHandler.Register("FColorPicker:OnChangeG", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeG>(this));
	m_EventHandler.Register("FColorPicker:OnChangeB", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeB>(this));
	m_EventHandler.Register("FColorPicker:OnChangeHex", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeHex>(this));

	SetColor(F_COLOR_BLACK);
}

// ----------------------------------------------------------------
// Function:	SetColor
// Description: N/A
// ----------------------------------------------------------------
void FColorPicker::SetColor(const FColor32& Color, bool bUpdateH, bool bUpdateSV)
{
	m_Color = Color;

	if (bUpdateH || bUpdateSV)
	{
		vec3 HSV = RGBToHSV(Color);
		if (bUpdateH)
			m_PickerH->SetHSV(HSV);
		if (bUpdateSV)
			m_PickerSV->SetHSV(HSV);
	}

	m_TextBoxR->SetText(FStringFormat("%i", Color.GetR()));
	m_TextBoxG->SetText(FStringFormat("%i", Color.GetG()));
	m_TextBoxB->SetText(FStringFormat("%i", Color.GetB()));
	m_TextBoxHex->SetText(FStringFormat("%02x%02x%02x", Color.GetR(), Color.GetG(), Color.GetB()));

	m_ColorWidget->SetColor(Color);

	// Notify
	if (OnColorChanged)
		OnColorChanged(Color);
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeH
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeH(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	fp32 H = m_PickerH->GetH();
	vec2 SV = m_PickerSV->GetSV();
	vec3 HSV(H, SV[0], SV[1]);

	FColor32 RGB = HSVToRGB(HSV);
	SetColor(RGB, false, true);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeSV
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeSV(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	fp32 H = m_PickerH->GetH();
	vec2 SV = m_PickerSV->GetSV();
	vec3 HSV(H, SV[0], SV[1]);

	FColor32 RGB = HSVToRGB(HSV);
	SetColor(RGB, false, false);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeR
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeR(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Color.SetR(m_TextBoxR->GetText().ParseInt());
	SetColor(m_Color);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeG
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeG(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Color.SetG(m_TextBoxG->GetText().ParseInt());
	SetColor(m_Color);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeB
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeB(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Color.SetB(m_TextBoxB->GetText().ParseInt());
	SetColor(m_Color);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeHex
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeHex(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FInputEvent& InputEvent = Event.DynamicCast<FWidgetEvent_Input>()->GetInputEvent();

	if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().GetScanCode() == F_INPUT_KEY_ENTER)
	{
		uint32 Color = 0;
		m_TextBoxHex->GetText().Parse("%x", &Color);
		SetColor(FColor32((Color << 8) | 0xFF));
	}

	return true;
}
