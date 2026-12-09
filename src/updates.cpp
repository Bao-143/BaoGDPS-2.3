#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>

using namespace geode::prelude;

static const char* GITHUB_API = "https://api.github.com/repos/Bao-143/BaoGDPS-2.3/releases/latest";

static async::TaskHolder<web::WebResponse> g_updateTask;
static bool g_checked = false;

static void checkForUpdate() {
    auto req = web::WebRequest();
    req.userAgent("Bao-143-BaoGDPS-2.3-update-checker"); 
    req.timeout(asp::time::Duration::fromSecs(10));

    g_updateTask.spawn(req.get(GITHUB_API), [](web::WebResponse res) {
        if (!res.ok()) {
            log::warn("Update check failed: HTTP {}", res.code());
            return;
        }

        auto json = res.json();
        if (!json) return;

        std::string tag = (*json)["tag_name"].asString().unwrapOr("");
        std::string pageUrl = (*json)["html_url"].asString().unwrapOr("");
        if (tag.empty() || pageUrl.empty()) return;

        auto latest = VersionInfo::parse(tag);
        if (!latest) return;

        auto current = Mod::get()->getVersion();
        if (latest.unwrap() <= current) return; 

        
        if (Mod::get()->getSavedValue<std::string>("last-prompted") == tag) return;
        Mod::get()->setSavedValue("last-prompted", tag);

        createQuickPopup(
            "Update available",
            fmt::format(
                "A new version of <cy>{}</c> is available!\n\n"
                "Installed: <cr>{}</c>\nLatest: <cg>{}</c>\n\n"
                "Do you want to update?",
                Mod::get()->getName(), current.toVString(), tag
            ),
            "Later", "Update",
            [pageUrl](auto, bool update) {
                if (update) web::openLinkInBrowser(pageUrl);
            }
        );
    });
}


class $modify(UpdateMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (!g_checked) {
            g_checked = true;
            checkForUpdate();
        }
        return true;
    }
};
