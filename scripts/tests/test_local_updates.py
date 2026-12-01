"""Exercise real startup methods with server updates, activation and cached assets."""

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from test_startup_wake_word_hint import definition


ROOT = Path(__file__).resolve().parents[2]


@unittest.skipUnless(shutil.which("c++"), "requires a host C++23 compiler")
class LocalUpdateTests(unittest.TestCase):
    def run_cpp(self, source, locked):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            (path / "test.cc").write_text(source)
            flags = ["-DCONFIG_LOCAL_UPDATES_ONLY=1"] if locked else []
            result = subprocess.run(
                ["c++", "-std=c++23", *flags, str(path / "test.cc"),
                 "-o", str(path / "test")], capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            result = subprocess.run([str(path / "test")], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_update_offer_does_not_block_activation_or_loading_local_assets(self):
        application = (ROOT / "main/application.cc").read_text()
        methods = "\n".join(definition(application, signature) for signature in (
            "void Application::ActivationTask()",
            "void Application::CheckAssetsVersion()",
            "void Application::CheckNewVersion()",
        ))
        platform = r'''
            #include <cassert>
            #include <cstdio>
            #include <expected>
            #include <functional>
            #include <memory>
            #include <string>
            #define TAG "test"
            #define BOARD_NAME "test-board"
            #define ESP_LOGI(...) ((void)0)
            #define ESP_LOGW(...) ((void)0)
            #define ESP_LOGE(...) ((void)0)
            #define pdMS_TO_TICKS(value) (value)
            using esp_err_t = int;
            constexpr int ESP_OK = 0, ESP_ERR_TIMEOUT = 1;
            constexpr int MAIN_EVENT_ACTIVATION_DONE = 1;
            void vTaskDelay(int) {}
            void xEventGroupSetBits(int* bits, int value) { *bits |= value; }
            enum DeviceState { kDeviceStateIdle, kDeviceStateActivating, kDeviceStateUpgrading };
            enum class PowerSaveLevel { PERFORMANCE, LOW_POWER };
            namespace Lang::Strings {
                const char *FOUND_NEW_ASSETS="%s", *LOADING_ASSETS="assets", *PLEASE_WAIT="wait";
                const char *ERROR="error", *DOWNLOAD_ASSETS_FAILED="failed";
                const char *CHECKING_NEW_VERSION="checking", *CHECK_NEW_VERSION_FAILED="%d %s";
                const char *ACTIVATION="activation";
            }
            namespace Lang::Sounds { constexpr int OGG_UPGRADE=1, OGG_EXCLAMATION=2; }
            struct Scenario {
                bool update, needs_activation, mqtt, fail_first_check;
                int checks=0, upgrades=0, activations=0, shown_codes=0, marked_valid=0;
                int downloads=0, applies=0, erased_urls=0, protocol_starts=0;
                bool activated=false;
            } scenario;
            struct Error {
                std::string ToString() const { return "offline"; }
                const char* Message() const { return "offline"; }
            };
            struct Ota {
                std::expected<void, Error> CheckVersion() {
                    ++scenario.checks;
                    if (scenario.fail_first_check && scenario.checks == 1)
                        return std::unexpected(Error{});
                    return {};
                }
                bool HasNewVersion() { return scenario.update; }
                std::string GetFirmwareVersion() { return "99.0.0"; }
                std::string GetFirmwareUrl() { return "https://example.invalid/stock.bin"; }
                void MarkCurrentVersionValid() { ++scenario.marked_valid; }
                bool HasActivationCode() { return scenario.needs_activation && !scenario.activated; }
                bool HasActivationChallenge() { return HasActivationCode(); }
                std::string GetActivationCode() { return "123456"; }
                std::string GetActivationMessage() { return "bind device"; }
                esp_err_t Activate() {
                    ++scenario.activations;
                    if (scenario.activations == 1) return ESP_ERR_TIMEOUT;
                    scenario.activated=true;
                    return ESP_OK;
                }
                bool HasMqttConfig() { return scenario.mqtt; }
                bool HasWebsocketConfig() { return !scenario.mqtt; }
            };
            struct Display {
                void SetStatus(const char*) {}
                void SetChatMessage(const char*, const char*) {}
                bool SetEmotion(const char*) { return true; }
            };
            struct Board {
                static Board& GetInstance() { static Board board; return board; }
                Display* GetDisplay() { static Display display; return &display; }
                void SetPowerSaveLevel(PowerSaveLevel) {}
            };
            struct Assets {
                static Assets& GetInstance() { static Assets assets; return assets; }
                bool partition_valid() { return true; }
                bool Download(const std::string&, std::function<void(int,size_t)>) {
                    ++scenario.downloads;
                    return true;
                }
                void Apply() { ++scenario.applies; }
            };
            struct Settings {
                Settings(const char*, bool) {}
                std::string GetString(const char*) { return "https://example.invalid/assets.bin"; }
                void EraseKey(const char*) { ++scenario.erased_urls; }
            };
            struct Application {
                std::unique_ptr<Ota> ota_;
                bool assets_version_checked_=false;
                int events=0;
                int* event_group_=&events;
                DeviceState state=kDeviceStateActivating;
                void ActivationTask();
                void CheckAssetsVersion();
                void CheckNewVersion();
                void InitializeProtocol() {
                    assert(!scenario.needs_activation || scenario.activated);
                    assert(ota_->HasMqttConfig() || ota_->HasWebsocketConfig());
                    ++scenario.protocol_starts;
                }
                bool UpgradeFirmware(const std::string&, const std::string&) {
                    ++scenario.upgrades;
                    return false;  // Stock failure must still allow activation.
                }
                void ShowActivationCode(const std::string&, const std::string&) {
                    ++scenario.shown_codes;
                }
                void SetDeviceState(DeviceState value) { state=value; }
                DeviceState GetDeviceState() { return state; }
                void Schedule(std::function<void()> f) { f(); }
                void Alert(const char*, const char*, const char*, int) {}
            };
        '''
        checks = r'''
            int main() {
                for (bool mqtt : {false, true}) {
                    for (bool activation : {false, true}) {
                        for (bool update : {false, true}) {
                            scenario={update, activation, mqtt, true};
                            Application app;
                            app.ActivationTask();
                            assert(app.events & MAIN_EVENT_ACTIVATION_DONE);
                            assert(scenario.protocol_starts == 1);
                            assert(scenario.applies == 1);
                            assert(scenario.marked_valid == (activation ? 2 : 1));
                            assert(scenario.checks == (activation ? 3 : 2));
                            assert(scenario.activations == (activation ? 2 : 0));
                            assert(scenario.shown_codes == (activation ? 1 : 0));
            #ifdef CONFIG_LOCAL_UPDATES_ONLY
                            assert(scenario.upgrades == 0);
                            assert(scenario.downloads == 0);
                            assert(scenario.erased_urls == 0);
            #else
                            assert(scenario.upgrades == (update ? (activation ? 2 : 1) : 0));
                            assert(scenario.downloads == 1);
                            assert(scenario.erased_urls == 1);
            #endif
                        }
                    }
                }
            }
        '''
        for locked in (False, True):
            with self.subTest(locked=locked):
                self.run_cpp(platform + methods + checks, locked)

    def test_direct_firmware_and_asset_entry_points_reject_remote_writes(self):
        methods = "\n".join(definition((ROOT / name).read_text(), signature)
                            for name, signature in (
            ("main/application.cc", "bool Application::UpgradeFirmware("),
            ("main/ota.cc", "bool Ota::Upgrade("),
            ("main/assets.cc", "bool Assets::Download("),
        ))
        platform = r'''
            #include <cassert>
            #include <functional>
            #include <string>
            #define TAG "test"
            #define ESP_LOGW(...) ((void)0)
            using Callback = std::function<void(int, size_t)>;
            struct Application { bool UpgradeFirmware(const std::string&, const std::string&); };
            struct Ota { static bool Upgrade(const std::string&, Callback); };
            struct Assets { bool Download(std::string, Callback); };
        '''
        checks = r'''
            int main() {
                Application app;
                Assets assets;
                auto callback=[](int, size_t) { assert(false); };
                assert(!app.UpgradeFirmware("https://example.invalid/stock.bin", "99.0"));
                assert(!Ota::Upgrade("https://example.invalid/stock.bin", callback));
                assert(!assets.Download("https://example.invalid/assets.bin", callback));
            }
        '''
        self.run_cpp(platform + methods + checks, True)

    def test_mcp_does_not_advertise_disabled_update_tools(self):
        method = definition((ROOT / "main/mcp_server.cc").read_text(),
                            "void McpServer::AddUserOnlyTools()")
        platform = r'''
            #include <cassert>
            #include <functional>
            #include <initializer_list>
            #include <set>
            #include <string>
            #include <variant>
            #define TAG "test"
            #define ESP_LOGI(...) ((void)0)
            #define ESP_LOGW(...) ((void)0)
            #define ESP_LOGE(...) ((void)0)
            #define pdMS_TO_TICKS(value) (value)
            void vTaskDelay(int) { assert(false); }
            using ReturnValue = std::variant<bool, std::string>;
            constexpr int kPropertyTypeString=0;
            struct Property {
                Property()=default;
                Property(const char*, int, const char* = "") {}
                template<typename T> T value() const { return {}; }
            };
            struct PropertyList {
                PropertyList()=default;
                PropertyList(std::initializer_list<Property>) {}
                Property operator[](const char*) const { return {}; }
            };
            struct Board {
                static Board& GetInstance() { static Board board; return board; }
                std::string GetSystemInfoJson() { return "{}"; }
            };
            struct Application {
                static Application& GetInstance() { static Application app; return app; }
                void Schedule(std::function<void()>) { assert(false); }
                void Reboot() { assert(false); }
                bool UpgradeFirmware(const std::string&) { assert(false); return false; }
            };
            struct Settings {
                Settings(const char*, bool) {}
                void SetString(const char*, const std::string&) { assert(false); }
            };
            struct McpServer {
                std::set<std::string> names;
                void AddUserOnlyTools();
                template<typename F> void AddUserOnlyTool(
                    const char* name, const char*, PropertyList, F) { names.insert(name); }
            };
        '''
        checks = r'''
            int main() {
                McpServer server;
                server.AddUserOnlyTools();
                assert(server.names.contains("self.get_system_info"));
                assert(server.names.contains("self.reboot"));
            #ifdef CONFIG_LOCAL_UPDATES_ONLY
                assert(!server.names.contains("self.upgrade_firmware"));
                assert(!server.names.contains("self.assets.set_download_url"));
            #else
                assert(server.names.contains("self.upgrade_firmware"));
                assert(server.names.contains("self.assets.set_download_url"));
            #endif
            }
        '''
        for locked in (False, True):
            with self.subTest(locked=locked):
                self.run_cpp(platform + method + checks, locked)
