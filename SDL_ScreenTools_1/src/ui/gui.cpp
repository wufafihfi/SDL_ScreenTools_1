#include "gui.h"

#include "../app.h"
#include "../includeIMGUI.hpp"
#include "../log/LogSystem.h"
#include "../imguiExpand/imguiTool.h"
#include "../file/dataSaver.h"
#include "../file/FileFinder.h"

#include "../globalData.h"

#include <curl/curl.h>

#include <algorithm>
//#include <json/json.h>

static size_t CurlWriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

// ==================== 界面主题 ====================
namespace {

// 统一设置 ImGui 样式（仅执行一次）：深色底 + 蓝色强调 + 圆角，
// 让整体界面更现代、协调。只使用 ImGui 核心样式接口。
void ApplyUiTheme() {
    ImGuiStyle& s = ImGui::GetStyle();

    // 间距与圆角
    s.WindowPadding = ImVec2(16.0f, 16.0f);
    s.FramePadding = ImVec2(10.0f, 6.0f);
    s.ItemSpacing = ImVec2(10.0f, 8.0f);
    s.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
    s.IndentSpacing = 20.0f;
    s.ScrollbarSize = 12.0f;
    s.ScrollbarRounding = 6.0f;
    s.GrabRounding = 6.0f;
    s.WindowRounding = 0.0f;
    s.ChildRounding = 0.0f;
    s.FrameRounding = 6.0f;
    s.PopupRounding = 6.0f;
    s.DisabledAlpha = 0.45f;

    // 配色
    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.08f, 0.11f, 1.00f);
    c[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.12f, 0.16f, 1.00f);
    c[ImGuiCol_PopupBg] = ImVec4(0.12f, 0.14f, 0.18f, 0.98f);
    c[ImGuiCol_Border] = ImVec4(0.45f, 0.50f, 0.60f, 0.12f);
    c[ImGuiCol_FrameBg] = ImVec4(0.16f, 0.18f, 0.23f, 1.00f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.23f, 0.29f, 1.00f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.24f, 0.27f, 0.34f, 1.00f);
    c[ImGuiCol_TitleBg] = ImVec4(0.08f, 0.09f, 0.12f, 1.00f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.10f, 0.12f, 0.16f, 1.00f);
    c[ImGuiCol_Button] = ImVec4(0.22f, 0.50f, 0.90f, 1.00f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.30f, 0.58f, 0.96f, 1.00f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.18f, 0.42f, 0.78f, 1.00f);
    c[ImGuiCol_Header] = ImVec4(0.22f, 0.50f, 0.90f, 0.35f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.22f, 0.50f, 0.90f, 0.55f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.22f, 0.50f, 0.90f, 0.75f);
    c[ImGuiCol_Separator] = ImVec4(0.45f, 0.50f, 0.60f, 0.30f);
    c[ImGuiCol_CheckMark] = ImVec4(0.35f, 0.78f, 0.95f, 1.00f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.22f, 0.50f, 0.90f, 1.00f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.30f, 0.58f, 0.96f, 1.00f);
    c[ImGuiCol_Text] = ImVec4(0.92f, 0.93f, 0.96f, 1.00f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.58f, 0.64f, 1.00f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0.07f, 0.08f, 0.11f, 1.00f);
    c[ImGuiCol_ScrollbarGrab] = ImVec4(0.30f, 0.33f, 0.40f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.38f, 0.42f, 0.50f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.45f, 0.50f, 0.58f, 1.00f);
}

} // namespace

bool Gui::Init(App* app) {
    app_ = app;

    SDL_Window* window = app_->mainWindow();
    SDL_Renderer* renderer = app_->mainRenderer();

    SDL_GetWindowPosition(window, &gData::mainWindowX, &gData::mainWindowY);
    SDL_GetWindowSize(window, &gData::mainWindowW, &gData::mainWindowH);

    gData::toolFontFinder.SetRootPath(app_->GetPathStruct()->fontDictionaryPath_.u8string());
    gData::toolFontFinder.SetFontMode(gData::isFontMode);
    gData::toolFontFinder.SetRecursive(false);
    gData::toolFontFinder.SetCaseSensitive(true);
    gData::toolFontFinder.Rescan();

    gData::textureFinder.SetRootPath(app_->GetPathStruct()->imagePathStr_);
    gData::textureFinder.SetExtensions({ ".png", ".jpg" });
    gData::textureFinder.SetRecursive(false);
    gData::textureFinder.SetCaseSensitive(true);
    gData::textureFinder.Rescan();

    texture = IMG_LoadTexture(app->mainRenderer(),
        gData::textureFinder.Get(gData::bkImgSelected).fullPath.c_str()
    );
    if (!texture) {
        LOG_ERROR_STREAM << u8"图片加载失败: " << SDL_GetError();
        SDL_Log(u8"图片加载失败: %s", SDL_GetError());
    }

    return true;
}

void Gui::Shutdown() {
    if (texture) {
        SDL_DestroyTexture(texture);
        texture = nullptr;
    }
}

void Gui::imguiDraw() {
    ImguiMainWindow();
    //ImGui::ShowDemoWindow();
    //static bool showLog = true;
    SHOW_LOG_WINDOW(&gData::debugMode);
}

bool pageChangeAnim(int direction);

void Gui::ImguiMainWindow()
{
    // 首帧应用一次全局主题
    static bool themeReady = false;
    if (!themeReady) {
        ApplyUiTheme();
        themeReady = true;
    }

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoSavedSettings;

    ImGui::Begin(u8"主窗口", nullptr, flags);

    static int current_tab = 0;
    const char* tab_names[] = { u8"功能",u8"AI", u8"设置", u8"关于" };

    ImGui::BeginChild("LeftTabs", ImVec2(120, 0), true);

    static bool first_frame = true;
    static const ImVec4 btnColor = ImGui::GetStyleColorVec4(ImGuiCol_Button);
    static ImVec2 highlight_pos = ImVec2(0, 0);
    static ImVec2 target_pos = ImVec2(ImGui::GetCursorPosX(), 20);
    static ImVec2 size = ImVec2(120, 40);

    highlight_pos = TweenVec2("LeftTabs", "highlight", target_pos, 0.2f);

    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(
        highlight_pos,
        ImVec2(highlight_pos.x + size.x, highlight_pos.y + size.y),
        ImGui::GetColorU32(btnColor),
        4.0f
    );

    ImGui::Dummy(ImVec2(0, 2));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 20));
    ImGui::PushStyleVar(ImGuiStyleVar_SelectableRounding, 4.0f);
    for (int i = 0; i < 4; i++) {
        ImGui::PushID(i);
        ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(1, 1, 1, 0.1f));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(1, 1, 1, 0.15f));

        if (ImGui::Selectable(tab_names[i], current_tab == i)) {
            current_tab = i;
            target_pos = ImGui::GetItemRectMin();
        }
        if (first_frame) {
            first_frame = false;
            target_pos = ImGui::GetItemRectMin();
            ImVec2 itemMax = ImGui::GetItemRectMax();
            size = ImVec2(itemMax.x - target_pos.x, itemMax.y - target_pos.y);
        }

        ImGui::PopStyleColor(3);
        ImGui::PopID();
        ImGui::Dummy(ImVec2(0, 10));
    }
    ImGui::PopStyleVar(2);
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("Content", ImVec2(0, 0), true);
    switch (current_tab) {
    case 0: rightChildWindow_0(); break;
    case 1: rightChildWindow_1(); break;
    case 2: rightChildWindow_2(); break;
    case 3: rightChildWindow_3(); break;
    }

    // 切换页面时的淡入动效：用背景色遮罩从完全不透明衰减到透明
    static int prev_tab = current_tab;
    static float fade_alpha = 0.0f;
    if (prev_tab != current_tab) {
        prev_tab = current_tab;
        fade_alpha = 1.0f;
    }
    if (fade_alpha > 0.0f) {
        fade_alpha = max(0.0f, fade_alpha - ImGui::GetIO().DeltaTime * 5.0f);
        ImVec2 o_min = ImGui::GetWindowPos();
        ImVec2 o_max = ImVec2(o_min.x + ImGui::GetWindowSize().x,
                              o_min.y + ImGui::GetWindowSize().y);
        ImGui::GetWindowDrawList()->AddRectFilled(
            o_min, o_max,
            ImGui::GetColorU32(ImGuiCol_WindowBg, fade_alpha),
            0.0f);
    }

    ImGui::EndChild();

    ImGui::End();
}

inline bool PlaneSelector(const char* id, ImVec2* coord, ImVec2 size);

void Gui::rightChildWindow_0() {
    static int WindowX = gData::toolWindowX;
    static int WindowY = gData::toolWindowY;
    static int WindowW = gData::toolWindowW;
    static int WindowH = gData::toolWindowH;
    static SDL_Rect rect = app_->GetDisplayRect();

    //位置
    static ImVec2 planeSize = ImVec2(400, 250);
    static ImVec2 lastPos = ImVec2(0, 0);
    static ImVec2 pos = ImVec2(
        gData::windowPos.x / rect.w,
        gData::windowPos.y / rect.h
    );
    ImGui::SeparatorText(u8"时钟设置");

    if (MyToggle(u8"显示时钟", &gData::toolWindowIsShow)) {
        app_->SetToolVisible(gData::toolWindowIsShow);
    }

    /////////////////////
    static bool disabled = gData::toolWindowIsShow;
    ImGui::BeginDisabled(disabled);

    if (ImGui::Button(u8"刷新窗口")) {
        app_->ResetWindowState();
    }

    ImGui::Text(u8"时钟显示位置:");
    if (!PlaneSelector("##plane1", &pos, planeSize)) {// 有 !
        if ((pos.x != lastPos.x) || (pos.y != lastPos.y)) {
            lastPos = pos;
            SaveConfig(app_);
        }
    }
    gData::windowPos = ImVec2(
        pos.x * rect.w,
        pos.y * rect.h
    );
    ImGui::TextColored(ImVec4(0.55f, 0.78f, 1.00f, 1.00f),
        u8"X:%0.1f  Y:%0.1f", pos.x, pos.y);

    //大小
    static int lastTimeTextSize = 0;
    static int timeTextSize = gData::timeTextSize;
    if (ImGui::SliderInt(u8"字体大小", &timeTextSize, 5, 250)) {
        gData::timeTextSizeChanged = true;
        gData::timeTextSize = timeTextSize;
    }
    if (!ImGui::IsItemActive()) {
        if (timeTextSize != lastTimeTextSize) {
            lastTimeTextSize = timeTextSize;
            SaveConfig(app_);
        }
    }

    //颜色
    static float color[4] = {
        gData::timeColor.r / 255.0f,
        gData::timeColor.g / 255.0f,
        gData::timeColor.b / 255.0f,
        gData::timeColor.a / 255.0f
    };
    bool colorChanged = false;
    if (ImGui::ColorEdit3(u8"时钟颜色", color, ImGuiColorEditFlags_Float)) {
        colorChanged = true;
    }
    ImGui::TextDisabled(u8"(点击色块进入拾色器)");
    float alpha_pct = color[3] * 100.0f;
    if (ImGui::SliderFloat(u8"透明度", &alpha_pct, 0.0f, 100.0f, "%.0f%%")) {
        color[3] = alpha_pct / 100.0f;
        colorChanged = true;
    }
    gData::timeColor.r = (Uint8)(color[0] * 255.0f + 0.5f);
    gData::timeColor.g = (Uint8)(color[1] * 255.0f + 0.5f);
    gData::timeColor.b = (Uint8)(color[2] * 255.0f + 0.5f);
    gData::timeColor.a = (Uint8)(color[3] * 255.0f + 0.5f);
    if (colorChanged) {
        SaveConfig(app_);
    }

    //选择文件
    //字体
    const char* toolFontPreview = (gData::toolFontSelected >= 0 && gData::toolFontSelected < gData::toolFontFinder.GetNamesCount())
        ? gData::toolFontFinder.Get(gData::toolFontSelected).fileName.c_str()
        : u8"<选择文件>";

    if (ImGui::BeginCombo(u8"时间字体选择", toolFontPreview)) {
        for (int i = 0; i < gData::toolFontFinder.GetNamesCount(); ++i) {
            const bool isSelected = (gData::toolFontSelected == i);
            if (ImGui::Selectable(
                (gData::toolFontFinder.Get(i).fileName + "##" + std::to_string(i)).c_str(),
                isSelected)
                ) {
                gData::toolFontSelected = i;
                gData::toolFontChangeFlag = true;
                SaveConfig(app_);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", gData::toolFontFinder.Get(i).fullPath.c_str());
            }
        }
        ImGui::EndCombo();
    }

    ImGui::EndDisabled();
    disabled = !gData::toolWindowIsShow;
    /////////////////////

    ImGui::Dummy(ImVec2(0, 6));
    ImGui::SeparatorText(u8"窗口设置");

    //背景
    const char* bkImgPreview = (gData::bkImgSelected >= 0 && gData::bkImgSelected < gData::textureFinder.GetNamesCount())
        ? gData::textureFinder.Get(gData::bkImgSelected).fileName.c_str()
        : u8"<选择文件>";

    if (ImGui::BeginCombo(u8"背景图选择", bkImgPreview)) {
        for (int i = 0; i < gData::textureFinder.GetNamesCount(); ++i) {
            const bool isSelected = (gData::bkImgSelected == i);
            if (ImGui::Selectable(
                (gData::textureFinder.Get(i).fileName + "##" + std::to_string(i)).c_str(),
                isSelected)
                ) {
                gData::bkImgSelected = i;
                // 先销毁旧纹理，避免切换背景图时泄漏显存
                if (texture) {
                    SDL_DestroyTexture(texture);
                    texture = nullptr;
                }
                texture = IMG_LoadTexture(app_->mainRenderer(),
                    gData::textureFinder.Get(i).fullPath.c_str()
                );
                if (!texture) {
                    LOG_ERROR_STREAM << u8"图片加载失败: " << SDL_GetError();
                    SDL_Log(u8"图片加载失败: %s", SDL_GetError());
                }
                SaveConfig(app_);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", gData::textureFinder.Get(i).fullPath.c_str());
            }
        }
        ImGui::EndCombo();
    }
}
void Gui::rightChildWindow_1() {
    ImGui::SeparatorText(u8"AI 助手");
    ImGui::TextDisabled(u8"该功能正在开发中，敬请期待。");

    /*
    // 1. 输入框和发送按钮
    ImGui::InputTextMultiline("##input", g_inputBuf, sizeof(g_inputBuf), ImVec2(-1, 80));

    bool busy = g_async.pending;
    if (busy) ImGui::BeginDisabled();

    if (ImGui::Button(u8"发送异步请求") && !busy) {
        std::string userInput = g_inputBuf;
        g_async.pending = true;
        g_async.result.clear();

        // 2. 后台线程发请求
        g_async.future = std::async(std::launch::async, [userInput]() -> std::string {
            // 用 JSONCPP 构造请求体
            Json::Value body;
            body["model"] = "qwen";
            Json::Value messages(Json::arrayValue);
            Json::Value msg;
            msg["role"] = "user";
            msg["content"] = userInput;
            messages.append(msg);
            body["messages"] = messages;
            body["max_tokens"] = 512;
            body["stream"] = false;

            Json::StreamWriterBuilder writer;
            writer["indentation"] = "";
            std::string bodyStr = Json::writeString(writer, body);

            // libcurl 发 POST
            CURL* curl = curl_easy_init();
            if (!curl) return "curl init failed";

            std::string response;
            struct curl_slist* headers = nullptr;
            headers = curl_slist_append(headers, "Content-Type: application/json");

            curl_easy_setopt(curl, CURLOPT_URL, "http://127.0.0.1:9931/v1/chat/completions");
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, bodyStr.c_str());
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, CurlWriteCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 300L);

            CURLcode res = curl_easy_perform(curl);
            if (res != CURLE_OK) {
                response = std::string("curl error: ") + curl_easy_strerror(res);
            }

            curl_slist_free_all(headers);
            curl_easy_cleanup(curl);

            if (res != CURLE_OK) return response;

            // 用 JSONCPP 解析响应
            Json::CharReaderBuilder reader;
            Json::Value root;
            std::string errs;
            std::istringstream ss(response);
            if (!Json::parseFromStream(reader, ss, &root, &errs)) {
                return u8"解析失败: " + errs;
            }

            try {
                return root["choices"][0]["message"]["content"].asString();
            }
            catch (const std::exception& e) {
                return std::string(u8"提取内容失败: ") + e.what();
            }
            });
    }

    if (busy) ImGui::EndDisabled();

    // 3. 每帧非阻塞检查 future
    if (g_async.pending && g_async.future.valid()) {
        if (g_async.future.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            {
                std::lock_guard<std::mutex> lock(g_async.mtx);
                g_async.result = g_async.future.get();
            }
            g_async.pending = false;
        }
    }

    // 4. 渲染状态或结果
    if (g_async.pending) {
        ImGui::TextColored(ImVec4(1, 1, 0, 1), u8"等待模型响应中...");
    }
    else if (!g_async.result.empty()) {
        ImGui::Separator();
        ImGui::TextWrapped("%s", g_async.result.c_str());
    }
    */
}
void Gui::rightChildWindow_2() {
    ImGui::SeparatorText(u8"调试与兼容性");
    ImGui::Dummy(ImVec2(0, 4));

    if (MyToggle(u8"调试模式", &gData::debugMode)) {
        // 调试模式无需写入配置，保持即时生效
    }
    ImGui::TextDisabled(u8"开启后会显示调试日志窗口。");
    ImGui::Dummy(ImVec2(0, 6));

    if (MyToggle(u8"启动时扫描系统字体(关闭后所选的系统字体将无法加载)", &gData::isFontMode)) {
        SaveConfig(app_);
    }
    ImGui::TextDisabled(u8"关闭可减少启动耗时，但自定义系统字体将不可用。");
}
void Gui::rightChildWindow_3() {
    ImGui::Dummy(ImVec2(0, 6));
    ImGui::SeparatorText(u8"关于");
    ImGui::Dummy(ImVec2(0, 6));

    ImGui::Text(u8"版本:v0.5-alpha");
    ImGui::Dummy(ImVec2(0, 4));
    ImGui::Indent(8.0f);
    ImGui::TextLinkOpenURL(u8"github仓库", u8"https://github.com/wufafihfi/SDL_ScreenTools_1");
    ImGui::Dummy(ImVec2(0, 4));
    ImGui::TextLinkOpenURL(u8"神秘小视频", u8"https://www.bilibili.com/video/BV1GJ411x7h7");
    ImGui::Unindent(8.0f);
}

//切换动画
bool pageChangeAnim(int direction) {
    ImVec2 window_pos = ImGui::GetWindowPos();
    ImVec2 window_size = ImGui::GetWindowSize();

    float padding_x = ImGui::GetStyle().WindowPadding.x;
    float padding_y = ImGui::GetStyle().WindowPadding.y;

    ImVec2 child_min_pos = ImVec2(0, window_pos.y + padding_y);
    ImVec2 contentSize = ImVec2(0, window_pos.y + window_size.y - padding_y);

    if (contentSize.x <= 0 || contentSize.y <= 0) return false;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    const char* owner = "PageTransition";
    const char* channel = "FillHeight";

    float targetHeight = 0.0f;
    if (direction > 0) {
        targetHeight = contentSize.y;
    }
    else if (direction < 0) {
        targetHeight = 0.0f;
    }
    else {
        return true;
    }

    float currentHeight = TweenF(owner, channel, targetHeight, 0.2f, iam_ease_out_cubic);

    ImVec2 rect_min = ImVec2(child_min_pos.x, child_min_pos.y);
    ImVec2 rect_max = ImVec2(child_min_pos.x + contentSize.x, child_min_pos.y + currentHeight);

    draw_list->AddRectFilled(
        rect_min,
        rect_max,
        ImGui::GetColorU32(ImGuiCol_Button),
        4.0f
    );

    bool isComplete = false;
    static int last_dir = direction;
    if (direction > 0) {
        isComplete = (currentHeight >= contentSize.y - 0.1f);
    }
    else {
        isComplete = (currentHeight <= 0.1f);
    }
    if (!isComplete  && direction != last_dir) {
        isComplete = true;
    }
    if (isComplete) {
        direction = last_dir;
    }

    return isComplete;
}

inline bool PlaneSelector(const char* id, ImVec2* coord, ImVec2 size = ImVec2(120, 120))
{
    ImGui::PushID(id);

    ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##plane", size);
    bool hovered = ImGui::IsItemHovered();
    bool active = ImGui::IsItemActive();

    bool changed = false;

    const float snap_threshold = 0.06f;
    const float snap_target = 0.5f;

    if (active && ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        ImVec2 mouse = ImGui::GetIO().MousePos;
        float nx = (mouse.x - p.x) / size.x;
        float ny = (mouse.y - p.y) / size.y;
        if (ImFabs(nx - snap_target) < snap_threshold) nx = snap_target;
        if (ImFabs(ny - snap_target) < snap_threshold) ny = snap_target;
        coord->x = ImClamp(nx, 0.0f, 1.0f);
        coord->y = ImClamp(ny, 0.0f, 1.0f);
        changed = true;
    }

    coord->x = std::clamp(coord->x, 0.0f, 1.0f);
    coord->y = std::clamp(coord->y, 0.0f, 1.0f);

    ImDrawList* draw = ImGui::GetWindowDrawList();

    ImU32 col_bg = ImGui::GetColorU32(ImGuiCol_FrameBg);
    ImU32 col_border = ImGui::GetColorU32(ImGuiCol_Border);
    ImU32 col_hover = ImGui::GetColorU32(ImGuiCol_ButtonHovered);
    ImU32 col_active = ImGui::GetColorU32(ImGuiCol_ButtonActive);
    ImU32 col_accent = ImGui::GetColorU32(ImGuiCol_CheckMark);
    ImU32 col_text = ImGui::GetColorU32(ImGuiCol_Text);

    // 网格线：用边框色，降低 alpha
    ImU32 col_grid = ImGui::GetColorU32(ImGuiCol_Border, 0.35f);

    // 背景
    draw->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), col_bg, 4.0f);

    // 网格线（4x4）
    for (int i = 1; i < 4; i++)
    {
        float t = i / 4.0f;
        draw->AddLine(ImVec2(p.x + size.x * t, p.y),
            ImVec2(p.x + size.x * t, p.y + size.y), col_grid);
        draw->AddLine(ImVec2(p.x, p.y + size.y * t),
            ImVec2(p.x + size.x, p.y + size.y * t), col_grid);
    }

    // 中段吸附高亮
    bool snap_x = ImFabs(coord->x - snap_target) < 0.001f;
    bool snap_y = ImFabs(coord->y - snap_target) < 0.001f;
    ImU32 snap_col = ImGui::GetColorU32(ImGuiCol_CheckMark, 0.6f);
    if (snap_x)
        draw->AddLine(ImVec2(p.x + size.x * 0.5f, p.y),
            ImVec2(p.x + size.x * 0.5f, p.y + size.y), snap_col, 2.0f);
    if (snap_y)
        draw->AddLine(ImVec2(p.x, p.y + size.y * 0.5f),
            ImVec2(p.x + size.x, p.y + size.y * 0.5f), snap_col, 2.0f);

    // 边框
    ImU32 border_col = active ? col_active : hovered ? col_hover : col_border;
    draw->AddRect(p, ImVec2(p.x + size.x, p.y + size.y), border_col, 4.0f, 0, active ? 2.0f : 1.0f);

    // 十字准线
    ImVec2 cursor_pos = ImVec2(p.x + coord->x * size.x, p.y + coord->y * size.y);
    ImU32 cross_col = ImGui::GetColorU32(ImGuiCol_CheckMark, 0.8f);
    draw->AddLine(ImVec2(cursor_pos.x, p.y), ImVec2(cursor_pos.x, p.y + size.y), cross_col);
    draw->AddLine(ImVec2(p.x, cursor_pos.y), ImVec2(p.x + size.x, cursor_pos.y), cross_col);

    // 当前点
    draw->AddCircleFilled(cursor_pos, 5.0f, col_accent);
    draw->AddCircle(cursor_pos, 5.0f, col_text, 0, 1.5f);

    ImGui::PopID();
    return changed;
}

void Gui::sdlDraw() {
    SDL_Window* window = app_->mainWindow();
    SDL_Renderer* renderer = app_->mainRenderer();

    SDL_GetWindowPosition(window, &gData::mainWindowX, &gData::mainWindowY);
    SDL_GetWindowSize(window, &gData::mainWindowW, &gData::mainWindowH);

    // 纹理加载失败时跳过绘制，避免无效渲染调用
    if (!texture) return;

    SDL_FRect dst = { 0, 0, gData::renderTarget_W, gData::renderTarget_H };
    SDL_RenderTexture(renderer, texture, NULL, &dst);  // NULL 表示整张纹理
}
