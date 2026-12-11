#include "i18n.h"
#include <cstring>

const wchar_t* I18n::Tr(int lang, const char* key) {
    auto eq = [&](const char* k) { return std::strcmp(key, k) == 0; };

    if (eq("home_title"))   return lang == 0 ? L"Главная" : (lang == 1 ? L"Home" : L"主页");
    if (eq("home_sub"))     return lang == 0 ? L"Токарно-фрезерная САПР/CAM система (Fanuc ISO / XZC)"
        : (lang == 1 ? L"Turn-Mill CAD/CAM System (Fanuc ISO / XZC)"
            : L"车铣复合数控编程系统 (Fanuc ISO / XZC)");

    if (eq("card_new"))     return lang == 0 ? L"Новый проект" : (lang == 1 ? L"New Project" : L"新建项目");
    if (eq("card_new_d"))   return lang == 0 ? L"Создать пустой чертёж XZ и настроить заготовку"
        : (lang == 1 ? L"Create blank XZ sketch and setup stock"
            : L"创建空白 XZ 草图并设置毛坯参数");
    if (eq("card_open"))    return lang == 0 ? L"Открыть файл" : (lang == 1 ? L"Open File" : L"打开文件");
    if (eq("card_open_d"))  return lang == 0 ? L"Загрузить управляющую программу .nc / .txt для проверки"
        : (lang == 1 ? L"Load .nc / .txt G-code program for backplot"
            : L"加载 .nc / .txt 数控程序进行刀轨仿真");
    if (eq("card_cfg"))     return lang == 0 ? L"Настройки" : (lang == 1 ? L"Settings" : L"系统设置");
    if (eq("card_cfg_d"))   return lang == 0 ? L"Параметры постпроцессора, стоек ЧПУ и интерфейса"
        : (lang == 1 ? L"Postprocessor, CNC controller and UI preferences"
            : L"后处理器、数控系统及界面参数设置");

    if (eq("home_specs")) {
        if (lang == 0) {
            return L"• Циклы точения: G71 (черновая с припуском на фаски/радиусы), G70 (чистовая), G72 (торцовка), G75 (канавки), G76 (резьба)\n"
                L"• Фрезеровка XZC: G12.1 (полярная интерполяция), G83 (сверление), подпрограммы M98/M99 и макросы #100..#105\n"
                L"• Управление 2D-холстом: колесо мыши — плавный зум, правая кнопка мыши (зажать) — перемещение детали";
        }
        if (lang == 1) {
            return L"• Turning cycles: G71 (roughing with chamfer/fillet allowance), G70 (finishing), G72 (facing), G75 (grooving), G76 (threading)\n"
                L"• XZC Milling: G12.1 (polar interpolation), G83 (peck drilling), M98/M99 subprograms and #100..#105 macro variables\n"
                L"• 2D Canvas controls: mouse wheel — smooth zoom, right-click drag — pan part";
        }
        return L"• 车削循环: G71 (保留倒角与圆角余量的粗车), G70 (精车), G72 (端面), G75 (切槽), G76 (螺纹切削)\n"
            L"• XZC 车铣复合: G12.1 (极坐标插补), G83 (深孔钻), M98/M99 子程序及 #100..#105 宏变量\n"
            L"• 2D 画布操作: 鼠标滚轮 — 平滑缩放, 按住右键拖动 — 平移零件";
    }

    if (eq("tab_cad"))      return lang == 0 ? L"1. Черчение" : (lang == 1 ? L"1. Sketch" : L"1. 绘图");
    if (eq("tab_tools"))    return lang == 0 ? L"2. Инструмент" : (lang == 1 ? L"2. Tools" : L"2. 刀具库");
    if (eq("tab_post"))     return lang == 0 ? L"3. Постпроцессор" : (lang == 1 ? L"3. Postprocessor" : L"3. 后处理器");
    if (eq("tab_setup"))    return lang == 0 ? L"4. Карта наладки" : (lang == 1 ? L"4. Setup Sheet" : L"4. 工艺单");
    if (eq("params_hdr"))   return lang == 0 ? L"Параметры обработки" : (lang == 1 ? L"Machining Setup" : L"加工参数设置");
    if (eq("cad_tools_hdr"))return lang == 0 ? L"Инструменты CAD" : (lang == 1 ? L"CAD Tools" : L"绘图工具");
    if (eq("tool_autoline"))return lang == 0 ? L"Автолиния" : (lang == 1 ? L"Auto-Line" : L"连续折线");
    if (eq("tool_guidex"))  return lang == 0 ? L"Вспом. X" : (lang == 1 ? L"Guide X" : L"辅助线 X");
    if (eq("tool_guidez"))  return lang == 0 ? L"Вспом. Z" : (lang == 1 ? L"Guide Z" : L"辅助线 Z");
    if (eq("tool_fillet"))  return lang == 0 ? L"Скругл. R" : (lang == 1 ? L"Fillet R" : L"倒圆角 R");
    if (eq("tool_chamfer")) return lang == 0 ? L"Фаска C" : (lang == 1 ? L"Chamfer C" : L"倒斜角 C");

    if (eq("btn_clear"))    return lang == 0 ? L"Очистить эскиз" : (lang == 1 ? L"Clear Sketch" : L"清空草图");
    if (eq("btn_undo"))     return lang == 0 ? L"Шаг назад" : (lang == 1 ? L"Undo Point" : L"撤销一步");
    if (eq("btn_gen_nc"))   return lang == 0 ? L"Создать УП (G71)" : (lang == 1 ? L"Generate NC" : L"生成程序 (G71)");
    if (eq("btn_open_nc"))  return lang == 0 ? L"Открыть .nc" : (lang == 1 ? L"Open .nc" : L"打开 .nc");
    if (eq("btn_sim"))      return lang == 0 ? L"Симуляция" : (lang == 1 ? L"Simulate" : L"刀轨仿真");
    if (eq("gcode_hdr"))    return lang == 0 ? L"УП (G-код)" : (lang == 1 ? L"NC Program" : L"数控代码 (NC)");
    if (eq("status_ready")) return lang == 0 ? L"Готов к работе | ЛКМ — применить инструмент, колесо — зум, ПКМ — сдвиг"
        : (lang == 1 ? L"Ready | LMB: Apply tool, Wheel: Zoom, RMB: Pan"
            : L"就绪 | 左键应用工具，滚轮缩放，右键平移");

    if (eq("cfg_title"))    return lang == 0 ? L"Настройки системы" : (lang == 1 ? L"System Settings" : L"系统设置");
    if (eq("cfg_sub"))      return lang == 0 ? L"Параметры интерфейса, заготовки по умолчанию и стойки ЧПУ"
        : (lang == 1 ? L"Interface, default stock and CNC controller preferences"
            : L"界面外观、默认毛坯及数控系统参数配置");
    if (eq("cfg_sec_ui"))   return lang == 0 ? L"Интерфейс и язык" : (lang == 1 ? L"Interface & Language" : L"界面与语言");
    if (eq("cfg_sec_cad"))  return lang == 0 ? L"Заготовка и сетка CAD" : (lang == 1 ? L"Default Stock & CAD Grid" : L"默认毛坯与绘图网格");
    if (eq("cfg_sec_cnc"))  return lang == 0 ? L"Стойка ЧПУ по умолчанию" : (lang == 1 ? L"Default CNC Controller" : L"默认数控系统");
    if (eq("cfg_theme"))    return lang == 0 ? L"Тема оформления:" : (lang == 1 ? L"Theme:" : L"界面主题:");
    if (eq("cfg_dark"))     return lang == 0 ? L"Тёмная" : (lang == 1 ? L"Dark" : L"深色");
    if (eq("cfg_light"))    return lang == 0 ? L"Светлая" : (lang == 1 ? L"Light" : L"浅色");
    if (eq("cfg_lang"))     return lang == 0 ? L"Язык:" : (lang == 1 ? L"Language:" : L"语言:");
    if (eq("cfg_stock_d"))  return lang == 0 ? L"Диаметр D (мм):" : (lang == 1 ? L"Stock D (mm):" : L"毛坯直径 D (mm):");
    if (eq("cfg_stock_l"))  return lang == 0 ? L"Вылет L (мм):" : (lang == 1 ? L"Overhang L (mm):" : L"伸出长度 L (mm):");
    if (eq("cfg_snap"))     return lang == 0 ? L"Шаг привязки CAD:" : (lang == 1 ? L"CAD Grid Snap:" : L"网格捕捉步距:");
    if (eq("cfg_ctrl"))     return lang == 0 ? L"Стойка ЧПУ:" : (lang == 1 ? L"Controller:" : L"数控系统:");
    if (eq("cfg_wcs"))      return lang == 0 ? L"Установ (G54..G56):" : (lang == 1 ? L"Work Offset:" : L"工件坐标系:");
    if (eq("cfg_coolant"))  return lang == 0 ? L"Подача СОЖ (M8/M9):" : (lang == 1 ? L"Coolant (M8/M9):" : L"冷却液 (M8/M9):");
    if (eq("cfg_on"))       return lang == 0 ? L"Включена" : (lang == 1 ? L"Enabled" : L"开启");
    if (eq("cfg_off"))      return lang == 0 ? L"Выключена" : (lang == 1 ? L"Disabled" : L"关闭");
    if (eq("cfg_back"))     return lang == 0 ? L"<- Назад на Главную" : (lang == 1 ? L"<- Back to Home" : L"<- 返回主页");

    if (eq("cfg_sec_upd"))  return lang == 0 ? L"Обновление программы (GitHub Releases)"
        : (lang == 1 ? L"Software Updates (GitHub Releases)"
            : L"软件更新 (GitHub Releases)");
    if (eq("cfg_upd_idle")) return lang == 0 ? L"Нажмите «Проверить обновления» для поиска новых версий в DAWUP/manya-cad-cam"
        : (lang == 1 ? L"Click \"Check for Updates\" to query DAWUP/manya-cad-cam"
            : L"点击“检查更新”以检索 DAWUP/manya-cad-cam 最新版本");
    if (eq("cfg_upd_chk"))  return lang == 0 ? L"Проверить обновления" : (lang == 1 ? L"Check for Updates" : L"检查更新");
    if (eq("cfg_upd_inst")) return lang == 0 ? L"Скачать и установить" : (lang == 1 ? L"Download & Install" : L"下载并安装");
    if (eq("cfg_upd_auto")) return lang == 0 ? L"Автопроверка при запуске" : (lang == 1 ? L"Auto-check on startup" : L"启动时自动检查");
    if (eq("post_hdr"))     return lang == 0 ? L"Настройки постпроцессора" : (lang == 1 ? L"Postprocessor Setup" : L"后处理器设置");
    if (eq("post_mode"))    return lang == 0 ? L"Режим оборотов:" : (lang == 1 ? L"Spindle Mode:" : L"主轴模式:");
    if (eq("post_cycles"))  return lang == 0 ? L"Циклы G71/G70" : (lang == 1 ? L"G71/G70 Cycles" : L"G71/G70 循环");
    if (eq("post_linear"))  return lang == 0 ? L"Линейный G01" : (lang == 1 ? L"Linear G01" : L"直线插补 G01");
    if (eq("post_regen"))   return lang == 0 ? L"Обновить код УП" : (lang == 1 ? L"Regenerate NC" : L"重新生成代码");
    if (eq("post_save"))    return lang == 0 ? L"Сохранить .nc" : (lang == 1 ? L"Save .nc File" : L"保存 .nc 文件");
    if (eq("tools_hdr"))    return lang == 0 ? L"Револьверная головка (T01..T08)" : (lang == 1 ? L"Turret Tool Library" : L"刀塔刀具库");
    if (eq("tools_edit"))   return lang == 0 ? L"Параметры выбранного инструмента" : (lang == 1 ? L"Selected Tool Parameters" : L"当前刀具参数");
    if (eq("tools_feed"))   return lang == 0 ? L"Подача F (мм/об):" : (lang == 1 ? L"Feed Rate F:" : L"进给速度 F:");
    if (eq("tools_rpm"))    return lang == 0 ? L"Обороты S:" : (lang == 1 ? L"Spindle RPM S:" : L"主轴转速 S:");
    if (eq("tools_rad"))    return lang == 0 ? L"Радиус / Диаметр:" : (lang == 1 ? L"Nose Radius / Dia:" : L"刀尖半径 / 直径:");
    if (eq("tools_active")) return lang == 0 ? L"Включён в обработку" : (lang == 1 ? L"Enabled in Program" : L"启用此刀具");
    if (eq("tools_off"))    return lang == 0 ? L"Отключён" : (lang == 1 ? L"Disabled" : L"已禁用");

    if (eq("setup_hdr"))    return lang == 0 ? L"Технологическая карта наладки ЧПУ" : (lang == 1 ? L"CNC Operator Setup Sheet" : L"数控加工工艺单");
    if (eq("setup_export")) return lang == 0 ? L"Сохранить карту (.txt)" : (lang == 1 ? L"Export Sheet (.txt)" : L"导出工艺单 (.txt)");

    return L"";
}
