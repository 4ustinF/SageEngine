#include "GameState.h"

using namespace SAGE;

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
	SAGE::AppConfig appConfig;
	appConfig.appName = L"WAW";
	appConfig.winWidth = 1280;
	appConfig.winHeight = 720;
	appConfig.debugDrawLimit = 20000;
	//appConfig.textureRoot = "../../Assets/Apps/WAW/Images";
	appConfig.textureRoot = "../../Assets/Images";
	appConfig.audioRoot = "../../Assets/Apps/WAW/Audio";
	// appConfig.assetRoot = "../../Assets"; // TODO:

	auto& app = MainApp();
	app.AddState<GameState>("GameState");
	app.Run(appConfig);
	return 0;
}
