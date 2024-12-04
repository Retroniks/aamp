// ----------------------------------------------------------------
// File: ui_colorpicker.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include <framework/base/container/propertyutil.h>
#include <framework/input/inputdrv.h>
#include <framework/graphics/raster/bitmap.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/widget/ui_textbox.h>
#include <framework/ui/layout/ui_layerlayout.h>
#include "ui_colorpicker.h"

F_CLASS_REGISTER(FColorWidget);

// ----------------------------------------------------------------
// Function:	HSVToRGB
// Description: N/A
// ----------------------------------------------------------------
static FColor32 HSVToRGB(const vec3& HSV)
{
    const fp32 R = FClamp01( FMath::Abs(HSV[0] * 6 - 3) - 1 );
    const fp32 G = FClamp01( 2 - FMath::Abs(HSV[0] * 6 - 2) );
    const fp32 B = FClamp01( 2 - FMath::Abs(HSV[0] * 6 - 4) );
    const vec3 Hue(R, G, B);

	return ((Hue - vec3(1)) * HSV[1] + vec3(1)) * HSV[2];
}

// ----------------------------------------------------------------
// Function:	RGBToHSV
// Description: N/A
// ----------------------------------------------------------------
static vec3 RGBToHSV(const FColor32& Color)
{
	const fp32 R = Color.GetRedF32();
	const fp32 G = Color.GetGreenF32();
	const fp32 B = Color.GetBlueF32();
	const fp32 Min = FMin3(R, G, B);
	const fp32 Max = FMax3(R, G, B);
	const fp32 Chroma = Max - Min;

	vec3 HSV;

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

// ----------------------------------------------------------------
// Function:	KelvinToRGB
// Description: N/A
// ----------------------------------------------------------------
static FColor32 KelvinToRGB(fp32 Kelvin)
{
	float Temp = Kelvin / 100.0f;
	float Red = 0.0f;
	float Green = 0.0f;
	float Blue = 0.0f;

	if (Temp <= 66)
	{
		Red = 255;
		Green = 99.4708025861f * FMath::Log(Temp) - 161.1195681661f;
		Blue = 0;

		if (Temp > 19)
			Blue = 138.5177312231f * FMath::Log(Temp - 10) - 305.0447927307f;
	}
	else
	{
		Red = 329.698727446f * FMath::Pow(Temp - 60, -0.1332047592f);
		Green = 288.1221695283f * FMath::Pow(Temp - 60, -0.0755148492f);
		Blue = 255;
	}

	return FColor32(
		FClamp(FMath::RoundToInt32(Red), 0, 255),
		FClamp(FMath::RoundToInt32(Green), 0, 255),
		FClamp(FMath::RoundToInt32(Blue), 0, 255)
	);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FColorWidget
// Description: N/A
// ----------------------------------------------------------------
FColorWidget::FColorWidget()
{
	m_Color = F_COLOR_WHITE;
	m_bPickable = true;

	m_EventHandler.Register("FColorWidget:SetColor", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SetColor>(this));
	m_EventHandler.Register("FColorWidget:OpenColorPicker", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OpenColorPicker>(this), true);
}

// ----------------------------------------------------------------
// Function:	Setup
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	Properties.GetPropertyValue("PICKABLE", m_bPickable);

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void FColorWidget::Paint(const FStyleSheet*, FCanvas* pCanvas, const FCanvasRect& Rect, int /*PaintFlags*/) const
{
	pCanvas->PaintRect(Rect, m_Color);
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::OnMouseClick(const FInputState&, int /*Button*/)
{
	if (m_bPickable)
	{
		InvokeEvent("FColorWidget:OnOpenColorPicker", new FWidgetEvent);
		InvokeEvent("FColorWidget:OpenColorPicker", new FWidgetEvent);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OpenColorPicker
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::Event_OpenColorPicker(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	FSharedPtr<FLayerLayout> Layer = FLayerLayout::FindParentLayerLayout(pUI, GetThis());
	FSharedPtr<FColorPicker> ColorPicker = FColorPicker::New(pUI);
	FSharedPtr<FCompoundWidget> Root = pUI->GetRootWidget();

	ColorPicker->SetColor(m_Color, RGBToHSV(m_Color));
	ColorPicker->m_OnColorChanged = FDelegate1<const FColor32&>::MemberConstruct<LThisClass, &LThisClass::SetColor>(this);
	ColorPicker->OpenWindow(Layer, GetThis(), FLayer::LAYERSIZERULE_DESIRED, FLayer::FLAG_MODAL | FLayer::FLAG_ANIMATE, true);

	pUI->LockMutex();

	if (ColorPicker->GetReturnCode() != FColorPicker::RETURNCODE_OK)
		InvokeEvent("FColorWidget:OnDismissColorPicker", new FWidgetEvent);

	pUI->UnlockMutex();

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_SetColor
// Description: N/A
// ----------------------------------------------------------------
bool FColorWidget::Event_SetColor(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	F_ASSERT(FSystem::GetCallingThreadId() == pUI->GetThreadId());

	// Set color from event
	FSharedPtr<FWidgetEvent_Parameter<FColor32>> ColorEvent = Event;
	SetColor(ColorEvent->GetParameter());

	return true;
}

// ----------------------------------------------------------------
// Function:	SetColor
// Description: N/A
// ----------------------------------------------------------------
void FColorWidget::SetColor(const FColor32& Color)
{
	if (m_Color != Color)
	{
		m_Color = Color;
		InvokeEvent("FColorWidget:OnColorChanged", new FWidgetEvent);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FColorPickerHSVComponent
// Description: N/A
// ----------------------------------------------------------------
FColorPickerHSVComponent::FColorPickerHSVComponent()
{
	m_bPicking = false;

	m_Constants = FGpuBuffer::NewUniquePtr();
	m_Constants->Create(F_GPU_BUFFER_CONSTANT, F_GPU_USAGE_STATIC, sizeof(LProgramConstants));
	m_Attrib.SetBlendMode(F_GPU_BLENDMODE_REPLACE);
	m_Attrib.SetProgramConstants(1, m_Constants.GetPtr());

	SetHSV(vec3(0, 0, 0));
}

// ----------------------------------------------------------------
// Function:	Setup
// Description: N/A
// ----------------------------------------------------------------
bool FColorPickerHSVComponent::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_Event = Properties.ReturnPropertyValue<FString>("CHANGEEVENT", "");

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void FColorPickerHSVComponent::Paint(const FStyleSheet*, FCanvas* pCanvas, const FCanvasRect& Rect, int /*PaintFlags*/) const
{
	const FCanvasRect RectUV = FCanvasRect::SizeConstruct(1, 1);
	pCanvas->PaintComplex(Rect, RectUV, &m_Attrib);
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FColorPickerHSVComponent::OnMouseClick(const FInputState& InputState, int /*Button*/)
{
	const FArrangedWidget& ArrangedWidget = GetArranged();
	const FCanvasRect& Rect = ArrangedWidget.GetRect();
	const ivec2 MousePosition = InputState.GetMousePosition();

	m_bPicking = true;
	m_HSVCoordinate = vec2(ArrangedWidget.GetLocalPosition(MousePosition)) / vec2(Rect.GetDimensions());

	GetUserInterface()->LockFocus(GetThis());
	InvokeEvent(m_Event, new FWidgetEvent);

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description: N/A
// ----------------------------------------------------------------
bool FColorPickerHSVComponent::OnMouseRelease(const FInputState&, int /*Button*/)
{
	m_bPicking = false;

	GetUserInterface()->UnlockFocus(GetThis());

	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description: N/A
// ----------------------------------------------------------------
bool FColorPickerHSVComponent::OnMouseMove(const FInputState& InputState)
{
	if (m_bPicking)
	{
		const FArrangedWidget& ArrangedWidget = GetArranged();
		const FCanvasRect& Rect = ArrangedWidget.GetRect();

		ivec2 MousePosition = InputState.GetMousePosition();
		MousePosition = ivec2::Clamp(MousePosition, Rect.GetTopLeftPosition(), Rect.GetBottomRightPosition());

		m_HSVCoordinate = vec2(ArrangedWidget.GetLocalPosition(MousePosition)) / vec2(Rect.GetDimensions());

		InvokeEvent(m_Event, new FWidgetEvent);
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
	m_Constants->Update(F_GPU_LOCALDATA_COPY, &Constants);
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
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void FColorPickerHComponent::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	// Paint vertical selector
	const FHashKey BrushName("FCOLORPICKER.VERTICAL");
	const FUIBrush& Brush = pStyleSheet->FindBrush(BrushName);

	const int BrushHeight = Brush.GetHeight();
	const int RectTop = Rect.GetTop() + FMath::RoundToInt32(m_HSVCoordinate.y * Rect.GetHeight() - (BrushHeight & ~1) / 2);
	const int RectBottom = RectTop + BrushHeight;

	const FCanvasRect BrushRect = FCanvasRect::PositionConstruct(Rect.GetLeft(), RectTop, Rect.GetRight(), RectBottom);

	Brush.Paint(pCanvas, BrushRect);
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
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void FColorPickerSVComponent::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);

	// Paint point selector
	ivec2 PickPosition = Rect.GetTopLeftPosition() + ivec2(m_HSVCoordinate * vec2(Rect.GetDimensions()));
	pStyleSheet->PaintBrush(pCanvas, "FCOLORPICKER.POINT", PickPosition);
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
// Function:	Setup
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_PickerH = FindChild("FColorPicker.H");
	m_PickerSV = FindChild("FColorPicker.SV");
	m_TextBoxR = FindChild("FColorPicker.R.TextBox");
	m_TextBoxG = FindChild("FColorPicker.G.TextBox");
	m_TextBoxB = FindChild("FColorPicker.B.TextBox");
	m_TextBoxHex = FindChild("FColorPicker.Hex.TextBox");
	m_TextBoxKelvin = FindChild("FColorPicker.Kelvin.TextBox");
	m_ColorWidget = FindChild("FColorPicker.Color");

	m_EventHandler.Register("FColorPicker:OnOK", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnOK>(this));
	m_EventHandler.Register("FColorPicker:OnCancel", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnCancel>(this));
	m_EventHandler.Register("FColorPicker:OnChangeH", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeH>(this));
	m_EventHandler.Register("FColorPicker:OnChangeSV", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeSV>(this));
	m_EventHandler.Register("FColorPicker:OnChangeR", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeR>(this));
	m_EventHandler.Register("FColorPicker:OnChangeG", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeG>(this));
	m_EventHandler.Register("FColorPicker:OnChangeB", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeB>(this));
	m_EventHandler.Register("FColorPicker:OnChangeHex", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeHex>(this));
	m_EventHandler.Register("FColorPicker:OnChangeKelvin", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnChangeKelvin>(this));

	SetColor(F_COLOR_BLACK, RGBToHSV(F_COLOR_BLACK));

	return true;
}

// ----------------------------------------------------------------
// Function:	SetColor
// Description: N/A
// ----------------------------------------------------------------
void FColorPicker::SetColor(const FColor32& RGB, const vec3& HSV, bool bUpdateH, bool bUpdateSV)
{
	m_Color = RGB;

	if (bUpdateH || bUpdateSV)
	{
		if (bUpdateH)
			m_PickerH->SetHSV(HSV);
		if (bUpdateSV)
			m_PickerSV->SetHSV(HSV);
	}

	m_TextBoxR->SetText(FStringFormat("%i", RGB.GetRedI8()));
	m_TextBoxG->SetText(FStringFormat("%i", RGB.GetGreenI8()));
	m_TextBoxB->SetText(FStringFormat("%i", RGB.GetBlueI8()));
	m_TextBoxHex->SetText(FStringFormat("%02x%02x%02x", RGB.GetRedI8(), RGB.GetGreenI8(), RGB.GetBlueI8()));

	m_ColorWidget->SetColor(RGB);

	// Notify
	if (m_OnColorChanged)
		m_OnColorChanged(RGB);
}

// ----------------------------------------------------------------
// Function:	Event_OnOK
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnOK(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	FPopupWindow::CloseWindow(FPopupWindow::RETURNCODE_OK);
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnCancel
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	FPopupWindow::CloseWindow(FPopupWindow::RETURNCODE_DISMISS);
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeH
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeH(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	const fp32 H = m_PickerH->GetH();
	const vec2 SV = m_PickerSV->GetSV();
	const vec3 HSV(H, SV[0], SV[1]);

	SetColor(HSVToRGB(HSV), HSV, false, true);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeSV
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeSV(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	const fp32 H = m_PickerH->GetH();
	const vec2 SV = m_PickerSV->GetSV();
	const vec3 HSV(H, SV[0], SV[1]);

	SetColor(HSVToRGB(HSV), HSV, false, false);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeR
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeR(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Color.SetRedI8(uint8(m_TextBoxR->GetText().ParseInt32()));
	SetColor(m_Color, RGBToHSV(m_Color));

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeG
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeG(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Color.SetGreenI8(uint8(m_TextBoxG->GetText().ParseInt32()));
	SetColor(m_Color, RGBToHSV(m_Color));

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeB
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeB(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Color.SetBlueI8(uint8(m_TextBoxB->GetText().ParseInt32()));
	SetColor(m_Color, RGBToHSV(m_Color));

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeHex
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeHex(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FInputEvent& InputEvent = FSafeCast<FWidgetEvent_Input>(Event)->GetInputEvent();

	if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().GetScanCode() == F_INPUT_KEY_RETURN)
	{
		uint32 Color = 0;
		m_TextBoxHex->GetText().Parse("%x", &Color);

		const FColor32 RGB((Color << 8) | 0xFF);
		const vec3 HSV = RGBToHSV(RGB);

		SetColor(RGB, HSV);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnChangeKelvin
// Description: N/A
// ----------------------------------------------------------------
bool FColorPicker::Event_OnChangeKelvin(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FInputEvent& InputEvent = FSafeCast<FWidgetEvent_Input>(Event)->GetInputEvent();

	if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().GetScanCode() == F_INPUT_KEY_RETURN)
	{
		float Kelvin = 6500.0f;
		m_TextBoxKelvin->GetText().Parse("%f", &Kelvin);

		const FColor32 RGB(KelvinToRGB(Kelvin));
		const vec3 HSV = RGBToHSV(RGB);

		SetColor(RGB, HSV);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	New
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FColorPicker> FColorPicker::New(FUserInterface* pUI)
{
	return pUI->InstanceLayout("ui_colorpicker");
}
