import QtQuick

QtObject {
    property string language: "zh"
    function t(key: string): string {
        return (language === "zh" ? zh : en)[key] || key;
    }
    readonly property var zh: ({
        current: "当前发射码", query: "指定时刻查询", settings: "终端设置",
        about: "档案说明", back: "[< 返回]", menuBack: "[< 菜单]", link: "离线 · 本地档案",
        disclaimer: "历史模型预测，不一定准确。", unavailable: "无法确定发射码",
        noEvidence: "该时刻的历史记录不足。", ambiguous: "历史记录互相矛盾。",
        copy: "复制", copyAll: "复制全部", allCodes: "全部发射码", copied: "%1 已复制",
        refresh: "> 重新推算", refreshValue: "自动 / 30S", refreshed: "已重新推算",
        confidence: "置信度", low: "低", medium: "中", high: "高",
        hitRate: "同档命中率", hitRateValue: "%1% · %2 年 %3 周", noHitRate: "暂无参考",
        cycle: "周期进度", instant: "推算时刻",
        invalidFormat: "格式须为 YYYY-MM-DD HH:MM，例如 2026-11-28 18:30。",
        invalidDate: "日期或时间无效。",
        unsupportedYear: "换算为 UTC 后须在 2019–9999 年之间。",
        invalidZone: "时区无效。", invalidLocalTime: "该本地时间因夏令时不存在或重复，请改用 UTC。",
        zone: "时区", local: "本机", beijing: "UTC+08", dateTime: "日期与时间",
        runQuery: "> 执行查询", useNow: "> 填入当前时刻", queryResult: "查询结果",
        language: "语言 / LANGUAGE", minimal: "极简启动",
        minimalHelp: "下次启动跳过自检与菜单，直接显示当前发射码。",
        texture: "CRT 扫描线与暗角", on: "开", off: "关",
        previewCurrent: "> 当前发射码页", replay: "> 重播开机自检",
        saveFailed: "设置未能写入磁盘，仅本次运行有效。", skip: "跳过", reboot: "重播",
        aboutTitle: "非官方《辐射 76》社区工具", version: "版本",
        purposeLabel: "用途", purpose: "离线推算 Alpha / Bravo / Charlie 发射井的八位发射码",
        methodLabel: "方法", method: "只采用查询年份之前的记录；不足或矛盾时不给出发射码",
        tiersLabel: "置信度", tiers: "距周期开始 <12H 低 / <24H 中 / 此后 高",
        dataLabel: "数据", data: "Nuka Knights / NukaCrypt",
        licenseLabel: "许可", license: "MIT · Qt 6 (LGPL-3.0)",
        fontLabel: "字体", font: "Liberation Mono · SIL OFL 1.1",
        legalLabel: "版权", legal: "《辐射 76》及相关名称归 Bethesda / ZeniMax 所有"
    })
    readonly property var en: ({
        current: "CURRENT CODES", query: "QUERY BY DATE",
        settings: "TERMINAL SETTINGS", about: "ARCHIVE NOTES", back: "[< BACK]", menuBack: "[< MENU]",
        link: "OFFLINE / LOCAL ARCHIVE",
        disclaimer: "History data model predictions are not always correct.",
        unavailable: "NO DEFINITIVE CODES",
        noEvidence: "Not enough historical records for this instant.",
        ambiguous: "Historical records disagree.",
        copy: "COPY", copyAll: "COPY ALL", allCodes: "ALL CODES", copied: "%1 COPIED",
        refresh: "> RECALCULATE", refreshValue: "AUTO / 30S", refreshed: "RECALCULATED",
        confidence: "CONFIDENCE", low: "LOW", medium: "MEDIUM", high: "HIGH",
        hitRate: "HIT RATE", hitRateValue: "%1% / %2, %3 WK", noHitRate: "NO REFERENCE",
        cycle: "CYCLE", instant: "INSTANT",
        invalidFormat: "Use YYYY-MM-DD HH:MM, e.g. 2026-11-28 18:30.",
        invalidDate: "Invalid date or time.",
        unsupportedYear: "The instant must fall within UTC years 2019–9999.",
        invalidZone: "Invalid time zone.",
        invalidLocalTime: "This local time is missing or repeated due to DST. Use UTC.",
        zone: "TIME ZONE", local: "LOCAL", beijing: "UTC+08", dateTime: "DATE & TIME",
        runQuery: "> RUN QUERY", useNow: "> USE CURRENT TIME", queryResult: "QUERY RESULT",
        language: "LANGUAGE / 语言", minimal: "MINIMAL STARTUP",
        minimalHelp: "Next launch skips boot and menu, opening current codes directly.",
        texture: "CRT SCANLINES & VIGNETTE", on: "ON", off: "OFF",
        previewCurrent: "> CURRENT CODES PAGE", replay: "> REPLAY BOOT SEQUENCE",
        saveFailed: "Could not save settings to disk. They apply to this session only.",
        skip: "SKIP", reboot: "REBOOT",
        aboutTitle: "UNOFFICIAL FALLOUT 76 COMMUNITY TOOL", version: "VERSION",
        purposeLabel: "PURPOSE", purpose: "Offline projection of the 8-digit Alpha / Bravo / Charlie silo codes",
        methodLabel: "METHOD", method: "Records from earlier years only; no codes when they are missing or disagree",
        tiersLabel: "CONFIDENCE", tiers: "Since cycle start: <12H LOW / <24H MEDIUM / later HIGH",
        dataLabel: "DATA", data: "Nuka Knights / NukaCrypt",
        licenseLabel: "LICENSE", license: "MIT / Qt 6 (LGPL-3.0)",
        fontLabel: "FONT", font: "Liberation Mono / SIL OFL 1.1",
        legalLabel: "LEGAL", legal: "Fallout 76 and related names belong to Bethesda / ZeniMax"
    })
}
