#include <windows.h>
#include <d3d9.h>
#include <format>
#include "toml++/toml.hpp"

#include "nya_dx9_hookbase.h"
#include "nya_commonmath.h"
#include "nya_commonhooklib.h"

#include "fo1.h"
#include "../nya-common-fouc/fo2versioncheck.h"
#include "chloemenulib.h"

void ValueEditorMenu(float& value) {
	ChloeMenuLib::BeginMenu();

	static char inputString[1024] = {};
	ChloeMenuLib::AddTextInputToString(inputString, 1024, true);
	ChloeMenuLib::SetEnterHint("Apply");

	if (DrawMenuOption(inputString + (std::string)"...", "", false, false) && inputString[0]) {
		value = std::stof(inputString);
		memset(inputString,0,sizeof(inputString));
		ChloeMenuLib::BackOut();
	}

	ChloeMenuLib::EndMenu();
}

void ValueEditorMenu(uint8_t& value) {
	ChloeMenuLib::BeginMenu();

	static char inputString[1024] = {};
	ChloeMenuLib::AddTextInputToString(inputString, 1024, true);
	ChloeMenuLib::SetEnterHint("Apply");

	if (DrawMenuOption(inputString + (std::string)"...", "", false, false) && inputString[0]) {
		value = std::stoi(inputString);
		memset(inputString,0,sizeof(inputString));
		ChloeMenuLib::BackOut();
	}

	ChloeMenuLib::EndMenu();
}

void ValueEditorMenu(uint32_t& value) {
	ChloeMenuLib::BeginMenu();

	static char inputString[1024] = {};
	ChloeMenuLib::AddTextInputToString(inputString, 1024, true);
	ChloeMenuLib::SetEnterHint("Apply");

	if (DrawMenuOption(inputString + (std::string)"...", "", false, false) && inputString[0]) {
		value = std::stoi(inputString);
		memset(inputString,0,sizeof(inputString));
		ChloeMenuLib::BackOut();
	}

	ChloeMenuLib::EndMenu();
}

#include "freecam.h"

void HookLoop() {}

bool bAirbreak = false;
bool bFunnyButton = false;

void MenuLoop() {
	ChloeMenuLib::BeginMenu();

	if (DrawMenuOption(std::format("Airbreak - {}", bAirbreak), "", false, false)) {
		bAirbreak = !bAirbreak;
	}

	if (DrawMenuOption(std::format("Funny Button - {}", bFunnyButton), "Hold the scrollwheel for the funny", false, false)) {
		bFunnyButton = !bFunnyButton;
	}

	if (DrawMenuOption(std::format("Free Camera - {}", FreeCam::bEnabled), "")) {
		FreeCam::ProcessMenu();
	}

	if (GetGameState() == GAME_STATE_RACE) {
		if (DrawMenuOption("Fix Car", "", false, false)) {
			if (auto ply = GetPlayer(0)) {
				ply->pCar->FixPart(eCarFixPart::BODY);
				ply->pCar->FixPart(eCarFixPart::ENGINE);
				ply->pCar->FixPart(eCarFixPart::UNK_2);
				ply->pCar->FixPart(eCarFixPart::UNK_3);
				ply->pCar->FixPart(eCarFixPart::WHEELS);
				ply->pCar->FixPart(eCarFixPart::SUSPENSION);
				ply->pCar->FixPart(eCarFixPart::UNK_6);
				ply->pCar->FixPart(eCarFixPart::WINDOWS);
				ply->pCar->FixPart(eCarFixPart::LIGHTS);
			}
		}
	}

	ChloeMenuLib::EndMenu();
}

void UpdateD3DProperties() {
	g_pd3dDevice = pDeviceD3d->pD3DDevice;
	ghWnd = pDeviceD3d->hWnd;
	nResX = nGameResolutionX;
	nResY = nGameResolutionY;
}

void MainLoop() {
	UpdateD3DProperties();

	CNyaTimer gTimer;
	gTimer.Process();

	if (!pGameFlow) return;

	FreeCam::bFirstMove = true;

	// todo
	//if (FreeCam::bEnabled && GetGameState() == GAME_STATE_MENU) {
	//	FreeCam::Process(pGameFlow->pMenuInterface->Scene.pCamera);
	//}

	if (!pLoadingScreen && GetGameState() == GAME_STATE_RACE) {
		if (bAirbreak) {
			auto ply = GetPlayer(0);
			auto car = ply->pCar;
			*car->GetVelocity() = {0, 0, 0};
			*car->GetAngVelocity() = {0, 0, 0};

			float fwd = 0;
			float uwd = 0;
			float swd = 0;
			if (IsKeyPressed(VK_LEFT)) swd -= 5;
			if (IsKeyPressed(VK_RIGHT)) swd += 5;
			if (IsKeyPressed(VK_UP)) fwd += 5;
			if (IsKeyPressed(VK_DOWN)) fwd -= 5;
			if (IsKeyPressed('W')) uwd += 5;
			if (IsKeyPressed('S')) uwd -= 5;
			if (IsKeyPressed(VK_LSHIFT)) {
				fwd *= 3;
				swd *= 3;
				uwd *= 3;
			}

			auto mat = car->GetMatrix();
			mat->p += fwd * mat->z * gTimer.fDeltaTime;
			mat->p += uwd * mat->y * gTimer.fDeltaTime;
			mat->p += swd * mat->x * gTimer.fDeltaTime;

			FO2MatrixToQuat(car->mMatrix, car->qQuaternion);
		}

		if (bFunnyButton && IsKeyPressed(VK_MBUTTON)) {
			auto ply = GetPlayer(0);
			auto car = ply->pCar;

			float fwd = (ply->fGasPedal - ply->fBrakePedal) * 5;
			float uwd = 0;
			float swd = ply->fOutputSteerAngle * 5;
			//if (ply->nIsUsingKeyboard) {
			//	swd = 0;
			//	if (ply->nSteeringKeyboardLeft) swd -= 5;
			//	if (ply->nSteeringKeyboardRight) swd += 5;
			//}
			if (IsKeyPressed('Q')) uwd += 5;
			if (IsKeyPressed('E')) uwd -= 5;

			auto mat = car->GetMatrix();
			*car->GetVelocity() += fwd * mat->z * gTimer.fDeltaTime;
			*car->GetVelocity() += uwd * mat->y * gTimer.fDeltaTime;
			*car->GetVelocity() += swd * mat->x * gTimer.fDeltaTime;
		}
	}

	CommonMain(false);
}

uintptr_t DrawHook_jmp = 0x47CA51;
void __attribute__((naked)) DrawHook() {
	__asm__ (
		"test ebp, ebp\n\t"
		"mov dword ptr [esp+0x2C], 0\n\t"
		"jmp %0\n\t"
			:
			:  "m" (DrawHook_jmp)
	);
}

auto UpdateCameraHooked_call = (void(__thiscall*)(void*, float))0x47F070;
void __fastcall UpdateCameraHooked(void* a1, void*, float a2) {
	UpdateCameraHooked_call(a1, a2);
	if (FreeCam::bEnabled) {
		FreeCam::Process(pCameraManager->pCamera);
	}
}

void MouseWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static bool bOnce = true;
	if (bOnce && FreeCam::bEnabled) {
		RAWINPUTDEVICE device;
		device.usUsagePage = 1;
		device.usUsage = 2;
		device.dwFlags = 256;
		device.hwndTarget = hWnd;
		RegisterRawInputDevices(&device, 1, sizeof(RAWINPUTDEVICE));
		bOnce = false;
	}

	switch (msg) {
		case WM_MOUSEWHEEL:
			nMouseWheelState += GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
			break;
		case WM_INPUT: {
			if (FreeCam::bEnabled) {
				RAWINPUT raw;
				UINT size = sizeof(raw);
				GetRawInputData((HRAWINPUT) lParam, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER));
				if (raw.header.dwType != RIM_TYPEMOUSE) return;
				FreeCam::fMouse[0] += raw.data.mouse.lLastX;
				FreeCam::fMouse[1] += raw.data.mouse.lLastY;
			}
		} break;
		default:
			break;
	}
}

BOOL WINAPI DllMain(HINSTANCE, DWORD fdwReason, LPVOID) {
	switch( fdwReason ) {
		case DLL_PROCESS_ATTACH: {
			DoFlatOutVersionCheck(FO2Version::FO1_1_1);

			ChloeMenuLib::RegisterMenu("FO1 Tweaker - gaycoderprincess", MenuLoop);
			NyaFO2Hooks::PlaceD3DHooks();
			NyaFO2Hooks::aEndSceneFuncs.push_back(MainLoop);
			if (*(uint32_t*)0x47CA47 == 0x44C7ED85) {
				NyaHookLib::PatchRelative(NyaHookLib::JMP, 0x47CA47, &DrawHook);
			}
			NyaFO2Hooks::PlaceWndProcHook();
			NyaFO2Hooks::aWndProcFuncs.push_back(MouseWndProc);

			UpdateCameraHooked_call = (void(__thiscall*)(void*, float))(*(uintptr_t*)0x662978);
			NyaHookLib::Patch(0x662978, &UpdateCameraHooked);
		} break;
		default:
			break;
	}
	return TRUE;
}