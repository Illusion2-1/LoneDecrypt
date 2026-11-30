import QtQuick

QtObject {
    property string language: "zh"
    function t(key: string): string {
        return (language === "zh" ? zh : en)[key] || key;
    }
    readonly property var zh: ({
        menu: "主菜单", current: "当前发射码", query: "指定时间查询", settings: "终端设置",
        about: "关于与使用说明", back: "< 返回上级", menuBack: "< 返回菜单",
        subtitle: "阿帕拉契亚 · 离线发射码终端", offline: "离线运行", predicted: "离线预测",
        disclaimer: "根据历史周期推算，非游戏服务器实时确认。", copy: "复制", copyAll: "复制全部",
        copied: "已复制到剪贴板", refresh: "刷新当前代码", refreshed: "当前预测已刷新",
        menuPrompt: "选择操作", localTime: "本机时间", autoRefresh: "每 30 秒自动更新 · 回到前台立即刷新",
        noEvidence: "历史依据不足，无法确定该时刻的代码。", ambiguous: "历史依据存在分歧，无法给出确定代码。",
        confidence: "预测置信度 · %1", low: "低", medium: "中", high: "高",
        cycleAge: "距预计周期开始约 %1 小时",
        historicalHitRate: "同档历史命中率 %1%（%2 年，%3 周）",
        noHistoricalHitRate: "该时刻暂无历史命中率参考。",
        invalidFormat: "请输入 YYYY-MM-DD HH:MM，例如 2026-11-28 18:30。",
        invalidDate: "日期或时间无效，请检查月份、日期和时分。",
        unsupportedYear: "查询时刻转换为 UTC 后须处于 2019–9999 年。",
        invalidZone: "请选择有效时区。", invalidLocalTime: "该本地时间因夏令时不存在或重复，请改用 UTC。",
        queryHelp: "输入日期和时间，按所选时区查询。", dateTime: "日期与时间", zone: "时区",
        local: "本机", beijing: "UTC+08", runQuery: "> 查询代码", useNow: "填入现在",
        queryResult: "指定时刻的预测", queryEmpty: "等待输入 / 尚未执行查询", queryChanged: "输入已修改，请重新查询。",
        language: "菜单语言 / LANGUAGE", languageHelp: "菜单和提示即时切换，开机自检保留英文。",
        minimal: "极简模式", minimalHelp: "下次启动直接显示当前代码，跳过开机动画与主菜单。仍可返回菜单修改设置。",
        texture: "CRT 屏幕纹理", textureHelp: "扫描线与暗角；关闭后文字更清晰。", enabled: "[开]", disabled: "[关]",
        saved: "设置自动保存", saveFailed: "设置未能写入磁盘，本次会话内仍有效。",
        previewCurrent: "打开当前代码页", replay: "重播开机动画", skip: "跳过", reboot: "重播",
        version: "版本", aboutText: "LoneDecrypt 是《辐射 76》非官方社区工具。内置历史档案，在本地预测 Alpha、Bravo、Charlie 三个发射井的八位代码，不需要联网。",
        modelHelp: "仅使用查询年份之前的历史记录。依据不足或存在分歧时，显示无法确定，不提供猜测的代码。日期查询支持本机时区、UTC 与 UTC+08。",
        credits: "数据来源：Nuka Knights / NukaCrypt\n字体：Liberation Mono · SIL OFL 1.1\n《辐射 76》及相关名称归 Bethesda / ZeniMax 所有。",
        unavailable: "暂无确定代码", observation: "查询时刻", votes: "参与投票的历史年份", conflicts: "存在冲突的历史年份"
    })
    readonly property var en: ({
        menu: "MAIN MENU", current: "CURRENT LAUNCH CODES", query: "QUERY A DATE & TIME", settings: "TERMINAL SETTINGS",
        about: "ABOUT / FIELD NOTES", back: "< BACK", menuBack: "< MAIN MENU",
        subtitle: "APPALACHIA / OFFLINE CODE TERMINAL", offline: "OFFLINE", predicted: "OFFLINE PREDICTION",
        disclaimer: "Estimated from history; not confirmed by game servers.", copy: "COPY", copyAll: "COPY ALL",
        copied: "Copied to clipboard", refresh: "REFRESH CURRENT CODES", refreshed: "Current prediction refreshed",
        menuPrompt: "SELECT AN OPERATION", localTime: "LOCAL TIME", autoRefresh: "Refreshes every 30s and when returning to the app",
        noEvidence: "Not enough historical evidence for this instant.", ambiguous: "Historical evidence disagrees. No definitive codes.",
        confidence: "Prediction confidence · %1", low: "Low", medium: "Medium", high: "High",
        cycleAge: "Elapsed since estimated cycle start: ~%1 h",
        historicalHitRate: "Historical hit rate for this tier: %1% (%2, %3 weeks)",
        noHistoricalHitRate: "No historical hit rate available for this instant.",
        invalidFormat: "Use YYYY-MM-DD HH:MM, e.g. 2026-11-28 18:30.",
        invalidDate: "Invalid date or time. Check the calendar date and clock.",
        unsupportedYear: "The instant must fall within UTC years 2019–9999.",
        invalidZone: "Select a valid time zone.", invalidLocalTime: "This local time is missing or repeated due to DST. Use UTC.",
        queryHelp: "Enter a date and time in the selected time zone.", dateTime: "DATE & TIME", zone: "TIME ZONE",
        local: "LOCAL", beijing: "UTC+08", runQuery: "> PREDICT CODES", useNow: "USE NOW",
        queryResult: "CODES AT SELECTED TIME", queryEmpty: "AWAITING INPUT / NO QUERY YET", queryChanged: "Input changed. Run the query again.",
        language: "MENU LANGUAGE / 语言", languageHelp: "Changes menus and messages. Boot text stays in English.",
        minimal: "MINIMAL MODE", minimalHelp: "Next launch opens current codes directly, skipping boot and menus. Settings remain accessible from the menu.",
        texture: "CRT SCREEN TEXTURE", textureHelp: "Scanlines and vignette. Turn off for clearer text.", enabled: "[ON]", disabled: "[OFF]",
        saved: "Settings are saved automatically", saveFailed: "Could not save settings to disk. Changes apply to this session only.",
        previewCurrent: "OPEN CURRENT CODES", replay: "REPLAY BOOT SEQUENCE", skip: "SKIP", reboot: "REBOOT",
        version: "VERSION", aboutText: "LoneDecrypt is an unofficial Fallout 76 community tool. It uses a bundled historical archive to predict eight-digit Alpha, Bravo and Charlie silo codes locally. No network required.",
        modelHelp: "Only records from earlier years are used. Missing or conflicting evidence is shown explicitly without guessed codes. Date queries support local time, UTC and UTC+08.",
        credits: "Data: Nuka Knights / NukaCrypt\nFont: Liberation Mono / SIL OFL 1.1\nFallout 76 and related names belong to Bethesda / ZeniMax.",
        unavailable: "NO DEFINITIVE CODES", observation: "QUERY INSTANT", votes: "VOTING HISTORICAL YEARS", conflicts: "CONFLICTING HISTORICAL YEARS"
    })
}
