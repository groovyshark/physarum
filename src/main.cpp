#include <spdlog/spdlog.h>

#include "App/App.hpp"

int main() {
    App app;

	if (!app.init()) {
        spdlog::error("main: Failed to initialize the application");
		return 1;
	}

	app.run();

	return 0;
}