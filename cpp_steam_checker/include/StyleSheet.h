#pragma once

#include <QString>

namespace StyleSheet {

// Modern Steam-inspired Dark Theme
inline const QString DARK_THEME = R"(
/* ===== BASE ===== */
* {
    font-family: "Segoe UI", "Inter", "Roboto", "Ubuntu", sans-serif;
    font-size: 13px;
    color: #E0E0E0;
}

QWidget {
    background-color: #1A1A2E;
    color: #E0E0E0;
}

QMainWindow {
    background-color: #161628;
}

/* ===== SCROLLBARS ===== */
QScrollBar:vertical {
    background: #1A1A2E;
    width: 10px;
    margin: 0;
    border: none;
}
QScrollBar::handle:vertical {
    background: #3A3A5A;
    min-height: 30px;
    border-radius: 5px;
    margin: 2px;
}
QScrollBar::handle:vertical:hover {
    background: #4A4A7A;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
}

QScrollBar:horizontal {
    background: #1A1A2E;
    height: 10px;
    margin: 0;
    border: none;
}
QScrollBar::handle:horizontal {
    background: #3A3A5A;
    min-width: 30px;
    border-radius: 5px;
    margin: 2px;
}
QScrollBar::handle:horizontal:hover {
    background: #4A4A7A;
}

/* ===== BUTTONS ===== */
QPushButton {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2A2A4A, stop:1 #1E1E3E);
    border: 1px solid #3A3A5A;
    border-radius: 6px;
    padding: 8px 16px;
    font-weight: 600;
    color: #E0E0E0;
}
QPushButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3A3A6A, stop:1 #2A2A4A);
    border-color: #4A4A8A;
}
QPushButton:pressed {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #1E1E3E, stop:1 #2A2A4A);
    border-color: #5A5A9A;
}
QPushButton:disabled {
    background: #1E1E3E;
    border-color: #2A2A4A;
    color: #6A6A8A;
}

QPushButton#primaryButton {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #1B6EFF, stop:1 #0056CC);
    border: none;
    color: white;
}
QPushButton#primaryButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3B86FF, stop:1 #1B6EFF);
}
QPushButton#primaryButton:pressed {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #0056CC, stop:1 #0044AA);
}

QPushButton#dangerButton {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #E04040, stop:1 #CC0000);
    border: none;
    color: white;
}
QPushButton#dangerButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FF5050, stop:1 #E04040);
}

QPushButton#successButton {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #20C060, stop:1 #10A040);
    border: none;
    color: white;
}
QPushButton#successButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #40E080, stop:1 #20C060);
}

/* ===== LINE EDITS & COMBO BOXES ===== */
QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QSpinBox, QDoubleSpinBox {
    background: #1E1E3E;
    border: 1px solid #3A3A5A;
    border-radius: 5px;
    padding: 6px 10px;
    color: #E0E0E0;
    selection-background-color: #1B6EFF;
}
QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
    border-color: #1B6EFF;
    background: #222242;
}
QLineEdit:hover, QComboBox:hover, QSpinBox:hover {
    border-color: #4A4A7A;
}

QComboBox::drop-down {
    border: none;
    width: 24px;
}
QComboBox::down-arrow {
    image: url(:/icons/chevron-down.svg);
    width: 12px;
    height: 12px;
}
QComboBox QAbstractItemView {
    background: #1E1E3E;
    border: 1px solid #3A3A5A;
    selection-background-color: #1B6EFF;
    outline: none;
}

/* ===== TABLES ===== */
QTableView, QTreeView, QListView {
    background: #1A1A2E;
    alternate-background-color: #1E1E3E;
    border: 1px solid #3A3A5A;
    border-radius: 6px;
    gridline-color: #2A2A4A;
    selection-background-color: #1B6EFF;
    selection-color: white;
    outline: none;
}
QHeaderView::section {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #222242, stop:1 #1A1A2E);
    border: none;
    border-right: 1px solid #3A3A5A;
    border-bottom: 1px solid #3A3A5A;
    padding: 8px 12px;
    font-weight: 600;
    color: #B0B0D0;
}
QHeaderView::section:first { border-top-left-radius: 6px; }
QHeaderView::section:last { border-top-right-radius: 6px; border-right: none; }

QTableView::item {
    padding: 6px 8px;
    border-bottom: 1px solid #2A2A4A;
}
QTableView::item:selected {
    background: #1B6EFF;
    color: white;
}

/* ===== TABS ===== */
QTabWidget::pane {
    border: 1px solid #3A3A5A;
    border-radius: 6px;
    background: #1A1A2E;
    margin-top: -1px;
}
QTabBar::tab {
    background: #1E1E3E;
    border: 1px solid #3A3A5A;
    border-bottom: none;
    border-top-left-radius: 6px;
    border-top-right-radius: 6px;
    padding: 10px 20px;
    margin-right: 2px;
    color: #A0A0C0;
    font-weight: 500;
}
QTabBar::tab:selected {
    background: #1A1A2E;
    border-color: #1B6EFF;
    color: #1B6EFF;
}
QTabBar::tab:hover:!selected {
    background: #222242;
    color: #E0E0E0;
}

/* ===== GROUP BOXES ===== */
QGroupBox {
    background: #1A1A2E;
    border: 1px solid #3A3A5A;
    border-radius: 8px;
    margin-top: 16px;
    padding-top: 16px;
    font-weight: 600;
    color: #B0B0D0;
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 16px;
    top: -2px;
    padding: 0 8px;
    background: #1A1A2E;
}

/* ===== PROGRESS BARS ===== */
QProgressBar {
    background: #1E1E3E;
    border: 1px solid #3A3A5A;
    border-radius: 6px;
    text-align: center;
    color: #E0E0E0;
    font-weight: 600;
    height: 20px;
}
QProgressBar::chunk {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #1B6EFF, stop:1 #00D4AA);
    border-radius: 5px;
}

/* ===== SLIDERS ===== */
QSlider::groove:horizontal {
    background: #2A2A4A;
    height: 6px;
    border-radius: 3px;
}
QSlider::handle:horizontal {
    background: #1B6EFF;
    border: 2px solid white;
    width: 18px;
    height: 18px;
    border-radius: 9px;
    margin: -6px 0;
}
QSlider::handle:horizontal:hover {
    background: #3B86FF;
}

/* ===== CHECKBOXES & RADIOS ===== */
QCheckBox, QRadioButton {
    spacing: 8px;
    color: #E0E0E0;
}
QCheckBox::indicator, QRadioButton::indicator {
    width: 18px;
    height: 18px;
    border-radius: 4px;
    border: 2px solid #3A3A5A;
    background: #1E1E3E;
}
QCheckBox::indicator:checked {
    background: #1B6EFF;
    border-color: #1B6EFF;
    image: url(:/icons/check.svg);
}
QRadioButton::indicator {
    border-radius: 9px;
}
QRadioButton::indicator:checked {
    background: #1B6EFF;
    border-color: #1B6EFF;
}

/* ===== TOOLTIPS ===== */
QToolTip {
    background: #2A2A4A;
    border: 1px solid #3A3A5A;
    border-radius: 4px;
    padding: 6px 10px;
    color: #E0E0E0;
    font-size: 12px;
}

/* ===== MENU ===== */
QMenu {
    background: #1E1E3E;
    border: 1px solid #3A3A5A;
    border-radius: 6px;
    padding: 4px;
}
QMenu::item {
    padding: 8px 24px;
    border-radius: 4px;
}
QMenu::item:selected {
    background: #1B6EFF;
}
QMenu::separator {
    height: 1px;
    background: #3A3A5A;
    margin: 4px 8px;
}

/* ===== DOCK WIDGETS ===== */
QDockWidget {
    titlebar-close-icon: url(:/icons/close.svg);
    titlebar-normal-icon: url(:/icons/undock.svg);
}
QDockWidget::title {
    background: #1E1E3E;
    padding: 8px 12px;
    border-bottom: 1px solid #3A3A5A;
    font-weight: 600;
    color: #B0B0D0;
}

/* ===== SPLITTERS ===== */
QSplitter::handle {
    background: #2A2A4A;
    width: 2px;
}
QSplitter::handle:horizontal { width: 2px; }
QSplitter::handle:vertical { height: 2px; }
QSplitter::handle:hover {
    background: #1B6EFF;
}

/* ===== STATUSBAR ===== */
QStatusBar {
    background: #161628;
    border-top: 1px solid #3A3A5A;
    color: #A0A0C0;
}
QStatusBar::item {
    border: none;
}

/* ===== TOOLBAR ===== */
QToolBar {
    background: #1E1E3E;
    border: none;
    border-bottom: 1px solid #3A3A5A;
    spacing: 4px;
    padding: 4px;
}
QToolBar::separator {
    background: #3A3A5A;
    width: 1px;
    margin: 4px 8px;
}

/* ===== CUSTOM WIDGETS ===== */
#statCard {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #222242, stop:1 #1A1A2E);
    border: 1px solid #3A3A5A;
    border-radius: 10px;
    padding: 16px;
}
#statCard:hover {
    border-color: #4A4A8A;
}

#statValue {
    font-size: 32px;
    font-weight: 700;
    color: #1B6EFF;
}
#statLabel {
    font-size: 12px;
    color: #8A8AAF;
    text-transform: uppercase;
    letter-spacing: 1px;
}

#hitRow {
    background: #1E1E3E;
    border-radius: 6px;
}
#hitRow:hover {
    background: #2A2A4A;
}
#hitRow.valueHit {
    border-left: 3px solid #20C060;
}
#hitRow.guardHit {
    border-left: 3px solid #00AAFF;
}

/* ===== ANIMATIONS ===== */
QPropertyAnimation { }
)";

// Light theme variant
inline const QString LIGHT_THEME = R"(
* { font-family: "Segoe UI", "Inter", sans-serif; font-size: 13px; color: #2D2D2D; }
QWidget { background: #F5F5F5; }
QMainWindow { background: #FFFFFF; }
/* ... abbreviated for brevity - full light theme would be similar */
)";

// Steam theme (Steam client colors)
inline const QString STEAM_THEME = R"(
* { font-family: "Motiva Sans", "Segoe UI", sans-serif; font-size: 13px; color: #C7D5E0; }
QWidget { background: #1B2838; }
QMainWindow { background: #171A21; }
QPushButton { background: #2A475E; border: 1px solid #3A5A7A; border-radius: 4px; padding: 6px 12px; }
QPushButton:hover { background: #3A6B8C; }
QPushButton#primaryButton { background: #1B6EFF; }
QTableView { background: #1B2838; alternate-background-color: #203040; gridline-color: #2A475E; }
QHeaderView::section { background: #171A21; color: #8F98A0; border: none; border-bottom: 1px solid #3A5A7A; }
QProgressBar { background: #1B2838; border: 1px solid #3A5A7E; }
QProgressBar::chunk { background: #2ECC71; }
QTabBar::tab { background: #1B2838; color: #8F98A0; border: 1px solid #2A475E; }
QTabBar::tab:selected { background: #1B2838; color: #66C0F4; border-color: #66C0F4; }
QGroupBox { border: 1px solid #2A475E; color: #8F98A0; }
QLineEdit, QComboBox, QSpinBox { background: #1B2838; border: 1px solid #3A5A7E; color: #C7D5E0; }
QScrollBar:vertical { background: #1B2838; width: 12px; }
QScrollBar::handle:vertical { background: #3A5A7E; min-height: 30px; border-radius: 6px; }
)";

inline QString getTheme(const QString& name) {
    if (name == "light") return LIGHT_THEME;
    if (name == "steam") return STEAM_THEME;
    return DARK_THEME;
}

} // namespace StyleSheet