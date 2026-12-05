#include "core/AppState.h"
#include "core/DbusNotifier.h"
#include "core/SettingsStore.h"
#include "core/UnixSocketClient.h"
#include "ui/MainWindow.h"

#include <base/event_loop.h>
#include <ui/application.h>

#include <chrono>
#include <iostream>
#include <string_view>

namespace {

int runIpcVerification()
{
    cutefish::base::EventLoop loop;
    pelliper::core::SettingsStore settings;
    pelliper::core::UnixSocketClient client(&loop);
    pelliper::core::AppState state(client, settings);

    bool pingOk = false;
    bool accountsDone = false;
    bool foldersDone = false;
    bool messagesDone = false;

    auto maybeFinish = [&]() {
        if (pingOk && accountsDone && foldersDone && messagesDone) {
            std::cout << "[verify-ipc] PASS: ping=ok, accounts=" << state.accounts().size()
                      << ", folders=" << state.folders().size()
                      << ", messages=" << state.messages().size() << '\n';
            loop.quit(0);
        }
    };

    client.onStatusChanged = [](const std::string& status) {
        std::cout << "[verify-ipc] status: " << status << '\n';
    };

    state.onAccountsChanged = [&]() {
        accountsDone = true;
        std::cout << "[verify-ipc] account.list -> " << state.accounts().size() << " account(s)\n";
        maybeFinish();
    };

    state.onFoldersChanged = [&]() {
        if (foldersDone) {
            return;
        }
        foldersDone = true;
        std::cout << "[verify-ipc] folder.list -> " << state.folders().size() << " folder(s)\n";
        if (!state.folders().empty()) {
            state.loadMessages(state.folders().front().id, 10, 0);
        } else {
            messagesDone = true;
        }
        maybeFinish();
    };

    state.onMessagesChanged = [&]() {
        messagesDone = true;
        std::cout << "[verify-ipc] message.list -> " << state.messages().size() << " message(s)\n";
        maybeFinish();
    };

    loop.startTimer(std::chrono::seconds(5), false, [&]() {
        std::cerr << "[verify-ipc] TIMEOUT waiting for pelliper-daemon IPC responses\n";
        loop.quit(1);
    });

    auto prevOnConnectionChanged = client.onConnectionChanged;
    client.onConnectionChanged = [&](bool connected) {
        if (prevOnConnectionChanged) {
            prevOnConnectionChanged(connected);
        }
        if (connected && !pingOk) {
            client.sendRequest("daemon.ping", cutefish::base::json::Value::object(),
                               [&](const cutefish::base::json::Value& result,
                                   const cutefish::base::json::Value& error) {
                                   pingOk = error.isNull();
                                   std::cout << "[verify-ipc] daemon.ping -> " << result.serialize(true) << '\n';
                                   maybeFinish();
                               });
        }
    };

    client.connectToDaemon();

    return loop.run();
}

} // namespace

int main(int argc, char** argv)
{
    bool headlessUiTest = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--verify-ipc") {
            return runIpcVerification();
        }
        if (std::string_view(argv[i]) == "--verify-ui-headless") {
            headlessUiTest = true;
        }
    }

    const auto platform = headlessUiTest
        ? cutefish::ui::Application::Platform::Headless
        : cutefish::ui::Application::Platform::Wayland;

    cutefish::ui::Application app(argc, argv, platform);
    app.setApplicationId("com.pelliper.PelliperCutefish");

    pelliper::core::SettingsStore settings;
    pelliper::core::UnixSocketClient client(&app.loop());
    pelliper::core::AppState state(client, settings);
    pelliper::core::DbusNotifier notifier(app.sessionBus());

    state.onNewMessageNotification = [&](const pelliper::core::MessageSummary& msg) {
        notifier.notifyNewMessage(msg);
    };

    pelliper::ui::MainWindow window(client, state, settings);
    window.show();
    client.connectToDaemon();

    if (headlessUiTest) {
        app.loop().startTimer(std::chrono::milliseconds(100), false, [&]() {
            std::cout << "[verify-ui-headless] PASS: MainWindow constructed and shown\n";
            app.loop().quit(0);
        });
    }

    return app.loop().run();
}
