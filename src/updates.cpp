#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

static const char* GITHUB_API = "https://api.github.com/repos/Bao-143/BaoGDPS-2.3/releases/latest";

static EventListener<web::WebTask> g_updateListener;
static bool g_checked = false;

static void checkForUpdate() {
    g_updateListener.bind([](web::WebTask::Event* e) {
        auto* res = e->getValue();
        if (!res) return;                     
        if (!res->ok()) {
            log::warn("Update check failed: HTTP {}", res->code());
            return;
        }

        auto json = res->json();
        if (!json) return;

        std::string tag = (*json)["tag_name"].asString().unwrapOr("");
        std::string pageUrl = (*json)["html_url"].asString().unwrapOr("");
        std::string notes = (*json)["name"].asString().unwrapOr(tag);
        if (tag.empty() || pageUrl.empty()) return;

        auto latest = VersionInfo::parse(tag);   
        if (!latest) return;

        auto current = Mod::get()->getVersion();
        if (latest.unwrap() <= current) return;  

        // mod get rect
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

    auto req = web::WebRequest();
    req.userAgent("Bao-143-BaoGDPS-2.3-update-checker"); /
    req.timeout(std::chrono::seconds(10));
    g_updateListener.setFilter(req.get(GITHUB_API));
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
