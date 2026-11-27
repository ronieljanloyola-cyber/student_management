#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFrame>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QStatusBar>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <QAbstractAnimation>
#include <QDateTime>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QStyle>
#include <QTimer>
#include <QVariantAnimation>

// -------------------------------------------------------------------
// Animated header banner.
// A slowly breathing gradient with a light sweep drifting across it,
// painted by hand so the top of the window is never flat or static.
// -------------------------------------------------------------------
class AnimatedHeader : public QWidget {
public:
    explicit AnimatedHeader(QWidget *parent = nullptr) : QWidget(parent) {
        setObjectName("headerBanner");
        setMinimumHeight(76);

        QTimer *ticker = new QTimer(this);
        ticker->setInterval(40);
        connect(ticker, &QTimer::timeout, this, [this]() {
            phase += 0.012;
            if (phase > 6.28318) phase -= 6.28318;
            update();
        });
        ticker->start();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        QPainterPath shell;
        shell.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
        painter.setClipPath(shell);

        const int hueShift = static_cast<int>(10.0 * std::sin(phase));
        QLinearGradient gradient(0, 0, width(), height());
        gradient.setColorAt(0.00, QColor::fromHsv(222, 190, 92));
        gradient.setColorAt(0.45, QColor::fromHsv(214 + hueShift, 180, 108));
        gradient.setColorAt(1.00, QColor::fromHsv(265, 170, 104));
        painter.fillPath(shell, gradient);

        // Soft diagonal highlight that drifts across the banner.
        const double sweep = std::fmod(phase * 0.16, 1.6) - 0.3;
        QLinearGradient shine((sweep - 0.28) * width(), 0,
                              (sweep + 0.28) * width(), height());
        shine.setColorAt(0.0, QColor(255, 255, 255, 0));
        shine.setColorAt(0.5, QColor(255, 255, 255, 18));
        shine.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter.fillPath(shell, shine);
    }

private:
    double phase = 0.0;
};

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Student Information, Grading & GWA Management System");
    resize(1160, 760);

    // Part 5.10: Automatically load saved data when the program starts
    fileManager.loadStudents(studentList);
    fileManager.loadSubjects(subjects);
    fileManager.loadGrades(grades);

    applyThemeStylesheet();
    setupUI();

    refreshStudentTable(studentList.getAllStudents());
    refreshSubjectTable(subjects);
    refreshGradeTable();
    refreshKPIStats();

    statusBar()->showMessage("Live system ready — Loaded records from students.txt, subjects.txt, and grades.txt.");
}

MainWindow::~MainWindow() {}

void MainWindow::closeEvent(QCloseEvent *event) {
    // Part 5.11: Save updated records before exiting the program
    saveAllData();
    event->accept();
}

void MainWindow::saveAllData() {
    fileManager.saveStudents(studentList);
    fileManager.saveSubjects(subjects);
    fileManager.saveGrades(grades);
}

void MainWindow::applyThemeStylesheet() {
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #eef2f6;
            color: #1e293b;
            font-family: "Segoe UI", Arial, sans-serif;
            font-size: 13px;
        }
        /* Labels must never paint a background of their own: they are drawn
           inside cards and group boxes that already supply one. */
        QLabel {
            background-color: transparent;
            background: transparent;
        }
        QLabel#appTitle {
            font-size: 21px;
            font-weight: 700;
            color: #0f172a;
        }
        QLabel#appSubtitle {
            font-size: 12px;
            color: #64748b;
        }
        QFrame#kpiCard {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-left: 4px solid #2563eb;
            border-radius: 8px;
            padding: 8px 12px;
        }
        QFrame#kpiCardTeal {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-left: 4px solid #0d9488;
            border-radius: 8px;
            padding: 8px 12px;
        }
        QFrame#kpiCardAmber {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-left: 4px solid #d97706;
            border-radius: 8px;
            padding: 8px 12px;
        }
        QFrame#kpiCardIndigo {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-left: 4px solid #4f46e5;
            border-radius: 8px;
            padding: 8px 12px;
        }
        QLabel#kpiTitle {
            font-size: 11px;
            font-weight: 700;
            color: #64748b;
        }
        QLabel#kpiValue {
            font-size: 18px;
            font-weight: 800;
            color: #0f172a;
        }
        QTabWidget::pane {
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            background-color: #ffffff;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #dce3ec;
            color: #475569;
            padding: 10px 18px;
            margin-right: 4px;
            border-top-left-radius: 7px;
            border-top-right-radius: 7px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #ffffff;
            color: #1d4ed8;
            border: 1px solid #cbd5e1;
            border-bottom-color: #ffffff;
        }
        QTabBar::tab:hover:!selected {
            background-color: #cbd5e1;
            color: #0f172a;
        }
        QGroupBox {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            margin-top: 0px;
            padding: 30px 12px 12px 12px;
            font-weight: 700;
            color: #1e3a8a;
        }
        /* The title lives inside the white card, not in the transparent
           margin band, so it never shows up as a grey pill. */
        QGroupBox::title {
            subcontrol-origin: padding;
            subcontrol-position: top left;
            left: 14px;
            top: 9px;
            padding: 0 4px;
            background-color: #ffffff;
            color: #1d4ed8;
        }
        QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {
            background-color: #f8fafc;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 6px 9px;
            color: #0f172a;
        }
        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
            border: 1.5px solid #2563eb;
            background-color: #ffffff;
        }
        QPushButton {
            background-color: #f1f5f9;
            color: #1e293b;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 7px 12px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #e2e8f0;
            border-color: #94a3b8;
        }
        QPushButton:pressed {
            background-color: #cbd5e1;
        }
        QPushButton#primaryBtn {
            background-color: #1d4ed8;
            color: #ffffff;
            border: none;
        }
        QPushButton#primaryBtn:hover {
            background-color: #2563eb;
        }
        QPushButton#accentBtn {
            background-color: #0d9488;
            color: #ffffff;
            border: none;
        }
        QPushButton#accentBtn:hover {
            background-color: #0f766e;
        }
        QPushButton#dangerBtn {
            background-color: #dc2626;
            color: #ffffff;
            border: none;
        }
        QPushButton#dangerBtn:hover {
            background-color: #b91c1c;
        }
        QTableWidget {
            background-color: #ffffff;
            alternate-background-color: #f8fafc;
            gridline-color: #e2e8f0;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            selection-background-color: #dbeafe;
            selection-color: #0f172a;
        }
        QTableWidget::item:hover {
            background-color: #eff6ff;
        }
        QHeaderView::section {
            background-color: #0f172a;
            color: #f8fafc;
            padding: 8px;
            border: none;
            border-right: 1px solid #1e293b;
            font-weight: 600;
        }
        QTextEdit#reportBox {
            background-color: #f8fafc;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 14px;
            font-family: "Consolas", "Courier New", monospace;
            font-size: 13px;
            color: #0f172a;
        }
        QStatusBar {
            background-color: #dce3ec;
            color: #1e293b;
            font-size: 12px;
            font-weight: 500;
        }
        /* ---- Animated banner ---- */
        QLabel#headerTitle {
            font-size: 21px;
            font-weight: 800;
            color: #ffffff;
            background-color: transparent;
            background: transparent;
        }
        QLabel#headerSubtitle {
            font-size: 12px;
            font-weight: 500;
            color: rgba(255, 255, 255, 0.92);
            background-color: transparent;
            background: transparent;
        }
        QLabel#headerClock {
            font-family: "Consolas", "Courier New", monospace;
            font-size: 12px;
            font-weight: 600;
            color: #ffffff;
            background-color: rgba(0, 0, 0, 0.22);
            border: 1px solid rgba(255, 255, 255, 0.32);
            border-radius: 6px;
            padding: 6px 10px;
        }
        QPushButton#headerBtn {
            background-color: rgba(255, 255, 255, 0.22);
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 0.55);
            border-radius: 6px;
            padding: 7px 14px;
            font-weight: 600;
        }
        QPushButton#headerBtn:hover {
            background-color: rgba(255, 255, 255, 0.36);
        }
        QPushButton#headerBtn:pressed {
            background-color: rgba(255, 255, 255, 0.12);
            padding-top: 8px;
            padding-bottom: 6px;
        }
        QPushButton#headerExitBtn {
            background-color: rgba(220, 38, 38, 0.85);
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 0.30);
            border-radius: 6px;
            padding: 7px 14px;
            font-weight: 600;
        }
        QPushButton#headerExitBtn:hover {
            background-color: #dc2626;
        }
        /* ---- Gradient primary / accent buttons ---- */
        QPushButton#primaryBtn {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                        stop:0 #2563eb, stop:1 #1d4ed8);
        }
        QPushButton#primaryBtn:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                        stop:0 #3b82f6, stop:1 #2563eb);
        }
        QPushButton#primaryBtn:pressed {
            background: #1e40af;
            padding-top: 8px;
            padding-bottom: 6px;
        }
        QPushButton#accentBtn {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                        stop:0 #0d9488, stop:1 #0f766e);
        }
        QPushButton#accentBtn:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                        stop:0 #14b8a6, stop:1 #0d9488);
        }
        QPushButton#accentBtn:pressed {
            background: #115e59;
            padding-top: 8px;
            padding-bottom: 6px;
        }
        /* ---- KPI cards react to the pointer ---- */
        QFrame#kpiCard:hover, QFrame#kpiCardTeal:hover,
        QFrame#kpiCardAmber:hover, QFrame#kpiCardIndigo:hover {
            background-color: #f5f9ff;
            border-left-width: 5px;
        }
        /* ---- Animated GWA meter ---- */
        QProgressBar#gwaMeter {
            background-color: #e2e8f0;
            border: none;
            border-radius: 5px;
        }
        QProgressBar#gwaMeter::chunk {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                        stop:0 #0d9488, stop:1 #34d399);
            border-radius: 5px;
        }
        QProgressBar#gwaMeter[state="fail"]::chunk {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                        stop:0 #b91c1c, stop:1 #f87171);
        }
        QProgressBar#gwaMeter[state="idle"]::chunk {
            background: #94a3b8;
        }
        /* ---- Floating toast ---- */
        QLabel#toast {
            background-color: rgba(15, 23, 42, 0.95);
            color: #f8fafc;
            border: 1px solid #1e293b;
            border-radius: 8px;
            padding: 10px 18px;
            font-size: 13px;
            font-weight: 600;
        }
        /* ---- Slim scrollbars ---- */
        QScrollBar:vertical {
            background: transparent;
            width: 10px;
            margin: 2px;
        }
        QScrollBar::handle:vertical {
            background: #cbd5e1;
            border-radius: 5px;
            min-height: 26px;
        }
        QScrollBar::handle:vertical:hover {
            background: #94a3b8;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }
        QScrollBar:horizontal {
            background: transparent;
            height: 10px;
            margin: 2px;
        }
        QScrollBar::handle:horizontal {
            background: #cbd5e1;
            border-radius: 5px;
            min-width: 26px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #94a3b8;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0;
        }
    )");
}

QWidget* MainWindow::createStatsBar() {
    QWidget *bar = new QWidget(this);
    QHBoxLayout *row = new QHBoxLayout(bar);
    row->setContentsMargins(0, 2, 0, 2);
    row->setSpacing(10);

    auto makeCard = [&](const QString& title, const QString& objName, QLabel*& valLabel) {
        QFrame *card = new QFrame();
        card->setObjectName(objName);

        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(card);
        shadow->setBlurRadius(18);
        shadow->setOffset(0, 2);
        shadow->setColor(QColor(15, 23, 42, 42));
        card->setGraphicsEffect(shadow);

        QVBoxLayout *v = new QVBoxLayout(card);
        v->setContentsMargins(6, 4, 6, 4);
        v->setSpacing(2);
        QLabel *t = new QLabel(title);
        t->setObjectName("kpiTitle");
        valLabel = new QLabel("0");
        valLabel->setObjectName("kpiValue");
        v->addWidget(t);
        v->addWidget(valLabel);
        row->addWidget(card);
    };

    makeCard("REGISTERED STUDENTS", "kpiCard", kpiStudentsLabel);
    makeCard("OFFERED SUBJECTS", "kpiCardTeal", kpiSubjectsLabel);
    makeCard("RECORDED GRADES", "kpiCardAmber", kpiGradesLabel);
    makeCard("SYSTEM AVG GWA", "kpiCardIndigo", kpiAvgGwaLabel);

    return bar;
}

void MainWindow::refreshKPIStats() {
    int stuCount = static_cast<int>(studentList.getAllStudents().size());
    int subCount = static_cast<int>(subjects.size());

    int gradedCount = 0;
    double weightedSum = 0.0;
    double unitSum = 0.0;

    for (const auto& g : grades) {
        if (g.gradeValue > 0.0) {
            gradedCount++;
            weightedSum += (g.gradeValue * g.units);
            unitSum += g.units;
        }
    }

    // The numbers roll up to their new values instead of blinking.
    animateCounter(kpiStudentsLabel, stuCount, 0);
    animateCounter(kpiSubjectsLabel, subCount, 0);
    animateCounter(kpiGradesLabel, gradedCount, 0);

    if (unitSum > 0.0) {
        animateCounter(kpiAvgGwaLabel, weightedSum / unitSum, 2);
    } else {
        kpiAvgGwaLabel->setProperty("numValue", 0.0);
        kpiAvgGwaLabel->setText("N/A");
    }
}

// ==========================================
// PART 7.10 - 7.16: Main Menu Integration
// ==========================================
void MainWindow::setupUI() {
    QWidget *central = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(16, 14, 16, 12);
    mainLayout->setSpacing(10);

    // Top Header Bar — animated gradient banner with a live clock
    AnimatedHeader *header = new AnimatedHeader(central);
    QHBoxLayout *topBar = new QHBoxLayout(header);
    topBar->setContentsMargins(20, 12, 16, 12);
    topBar->setSpacing(10);

    QVBoxLayout *titleBlock = new QVBoxLayout();
    titleBlock->setSpacing(2);

    QLabel *titleLabel = new QLabel("Academic Records & GWA Management System");
    titleLabel->setObjectName("headerTitle");
    QLabel *subtitleLabel = new QLabel("Linked List Student Storage • Subject Enrollment • Weighted GWA & Report Cards");
    subtitleLabel->setObjectName("headerSubtitle");

    titleBlock->addWidget(titleLabel);
    titleBlock->addWidget(subtitleLabel);

    clockLabel = new QLabel(QDateTime::currentDateTime().toString("ddd dd MMM  hh:mm:ss"));
    clockLabel->setObjectName("headerClock");

    QPushButton *saveAllBtn = new QPushButton("Save All to Disk");
    saveAllBtn->setObjectName("headerBtn");

    QPushButton *exitBtn = new QPushButton("Save && Exit");
    exitBtn->setObjectName("headerExitBtn");

    connect(saveAllBtn, &QPushButton::clicked, this, [this]() {
        saveAllData();
        refreshKPIStats();
        statusBar()->showMessage("All student, subject, and grade records saved to disk.");
        showToast("All student, subject, and grade records saved to disk.");
    });
    connect(exitBtn, &QPushButton::clicked, this, &QWidget::close);

    topBar->addLayout(titleBlock);
    topBar->addStretch();
    topBar->addWidget(clockLabel);
    topBar->addWidget(saveAllBtn);
    topBar->addWidget(exitBtn);

    QGraphicsDropShadowEffect *headerShadow = new QGraphicsDropShadowEffect(header);
    headerShadow->setBlurRadius(28);
    headerShadow->setOffset(0, 5);
    headerShadow->setColor(QColor(15, 23, 42, 78));
    header->setGraphicsEffect(headerShadow);

    tabWidget = new QTabWidget(this);
    // '&&' renders a literal '&' in widget text (a single '&' marks a shortcut).
    tabWidget->addTab(createStudentTab(), "1. Students && CRUD");
    tabWidget->addTab(createSubjectTab(), "2. Subjects && Enrollment");
    tabWidget->addTab(createGradeTab(),   "3. Grades && GWA");
    tabWidget->addTab(createReportTab(),  "4. Report Cards");

    // Every tab fades in as you switch, instead of snapping into place.
    connect(tabWidget, &QTabWidget::currentChanged, this, &MainWindow::animateTabSwitch);

    // Live clock in the banner, ticking every second.
    QTimer *clockTimer = new QTimer(this);
    connect(clockTimer, &QTimer::timeout, this, [this]() {
        clockLabel->setText(QDateTime::currentDateTime().toString("ddd dd MMM  hh:mm:ss"));
    });
    clockTimer->start(1000);

    mainLayout->addWidget(header);
    mainLayout->addWidget(createStatsBar());
    mainLayout->addWidget(tabWidget);
    setCentralWidget(central);
}

// ==========================================
// TAB 1: Student Registration, CRUD & Sorting
// ==========================================
QWidget* MainWindow::createStudentTab() {
    QWidget *tab = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout(tab);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(14);

    // Left Form: Registration & Update
    QGroupBox *formGroup = new QGroupBox("Student Profile Form");
    formGroup->setFixedWidth(345);
    QFormLayout *form = new QFormLayout(formGroup);
    form->setSpacing(8);

    stuIdEdit = new QLineEdit(); stuIdEdit->setPlaceholderText("e.g., 25050302");
    stuFirstEdit = new QLineEdit(); stuFirstEdit->setPlaceholderText("First name");
    stuLastEdit = new QLineEdit(); stuLastEdit->setPlaceholderText("Last name");
    stuAgeSpin = new QSpinBox(); stuAgeSpin->setRange(15, 100); stuAgeSpin->setValue(18);
    stuGenderCombo = new QComboBox(); stuGenderCombo->addItems({"Male", "Female", "Non-Binary", "Prefer not to say"});
    stuCourseEdit = new QLineEdit(); stuCourseEdit->setPlaceholderText("e.g., BSIS");
    stuYearSpin = new QSpinBox(); stuYearSpin->setRange(1, 6);
    stuSectionEdit = new QLineEdit(); stuSectionEdit->setPlaceholderText("e.g., 1-6");

    form->addRow("Student ID:", stuIdEdit);
    form->addRow("First Name:", stuFirstEdit);
    form->addRow("Last Name:", stuLastEdit);
    form->addRow("Age:", stuAgeSpin);
    form->addRow("Gender:", stuGenderCombo);
    form->addRow("Course:", stuCourseEdit);
    form->addRow("Year Level:", stuYearSpin);
    form->addRow("Section:", stuSectionEdit);

    QPushButton *addBtn = new QPushButton("Register Student");
    addBtn->setObjectName("primaryBtn");
    QPushButton *updBtn = new QPushButton("Update Student");
    QPushButton *profBtn = new QPushButton("View Individual Profile");
    QPushButton *clearBtn = new QPushButton("Clear Form");
    QPushButton *delBtn = new QPushButton("Delete Student");
    delBtn->setObjectName("dangerBtn");

    form->addRow(addBtn);
    form->addRow(updBtn);
    form->addRow(profBtn);
    form->addRow(clearBtn);
    form->addRow(delBtn);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddStudent);
    connect(updBtn, &QPushButton::clicked, this, &MainWindow::onUpdateStudent);
    connect(profBtn, &QPushButton::clicked, this, &MainWindow::onViewStudentProfile);
    connect(clearBtn, &QPushButton::clicked, this, &MainWindow::onClearStudentForm);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::onDeleteStudent);

    // Right Panel: Search, Sort & Table
    QVBoxLayout *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(10);

    QHBoxLayout *toolsLayout = new QHBoxLayout();
    stuSearchEdit = new QLineEdit();
    stuSearchEdit->setPlaceholderText("Type ID or Name to filter live...");
    QPushButton *searchBtn = new QPushButton("Search");
    searchBtn->setObjectName("primaryBtn");
    QPushButton *resetBtn = new QPushButton("Show All");
    QPushButton *sortIdBtn = new QPushButton("Sort by ID");
    QPushButton *sortNameBtn = new QPushButton("Sort by Name");

    toolsLayout->addWidget(stuSearchEdit);
    toolsLayout->addWidget(searchBtn);
    toolsLayout->addWidget(resetBtn);
    toolsLayout->addWidget(sortIdBtn);
    toolsLayout->addWidget(sortNameBtn);

    // Live filtering as user types
    connect(stuSearchEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (text.trimmed().isEmpty()) {
            refreshStudentTable(studentList.getAllStudents());
            return;
        }
        std::string q = text.trimmed().toStdString();
        Student* exact = studentList.searchByID(q);
        if (exact) {
            refreshStudentTable({*exact});
        } else {
            refreshStudentTable(studentList.searchByName(q));
        }
    });

    connect(searchBtn, &QPushButton::clicked, this, &MainWindow::onSearchStudent);
    connect(resetBtn, &QPushButton::clicked, this, [this]() {
        stuSearchEdit->clear();
        refreshStudentTable(studentList.getAllStudents());
    });
    connect(sortIdBtn, &QPushButton::clicked, this, &MainWindow::onSortByID);
    connect(sortNameBtn, &QPushButton::clicked, this, &MainWindow::onSortByName);

    studentTable = new QTableWidget(0, 7);
    studentTable->setHorizontalHeaderLabels({"Student ID", "First Name", "Last Name", "Age", "Gender", "Course", "Year & Sec"});
    studentTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    studentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    studentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    studentTable->setAlternatingRowColors(true);
    studentTable->verticalHeader()->setVisible(false);
    studentTable->verticalHeader()->setDefaultSectionSize(32);

    connect(studentTable, &QTableWidget::cellClicked, this, &MainWindow::onStudentTableClicked);

    rightLayout->addLayout(toolsLayout);
    rightLayout->addWidget(studentTable);

    layout->addWidget(formGroup);
    layout->addLayout(rightLayout);
    return tab;
}

void MainWindow::onClearStudentForm() {
    stuIdEdit->clear();
    stuFirstEdit->clear();
    stuLastEdit->clear();
    stuAgeSpin->setValue(18);
    stuGenderCombo->setCurrentIndex(0);
    stuCourseEdit->clear();
    stuYearSpin->setValue(1);
    stuSectionEdit->clear();
    stuIdEdit->setFocus();
}

void MainWindow::onAddStudent() {
    std::string id = stuIdEdit->text().trimmed().toStdString();
    std::string fName = stuFirstEdit->text().trimmed().toStdString();
    std::string lName = stuLastEdit->text().trimmed().toStdString();
    std::string course = stuCourseEdit->text().trimmed().toStdString();
    std::string sec = stuSectionEdit->text().trimmed().toStdString();

    if (id.empty() || fName.empty() || lName.empty() || course.empty()) {
        QMessageBox::warning(this, "Validation Error", "Please fill in Student ID, First Name, Last Name, and Course.");
        return;
    }

    Student s(id, fName, lName, stuAgeSpin->value(),
              stuGenderCombo->currentText().toStdString(), course,
              stuYearSpin->value(), sec);

    if (!studentList.insertStudent(s)) {
        QMessageBox::critical(this, "Duplicate ID", "A student with ID '" + QString::fromStdString(id) + "' already exists!");
        return;
    }

    fileManager.saveStudents(studentList);
    refreshStudentTable(studentList.getAllStudents());
    refreshKPIStats();
    statusBar()->showMessage("Registered student " + QString::fromStdString(id) + ".");
    showToast("Student " + QString::fromStdString(id) + " registered successfully.");
}

void MainWindow::onUpdateStudent() {
    std::string id = stuIdEdit->text().trimmed().toStdString();
    Student* s = studentList.searchByID(id);

    if (!s) {
        QMessageBox::critical(this, "Not Found", "Student ID '" + QString::fromStdString(id) + "' does not exist.");
        return;
    }

    s->firstName = stuFirstEdit->text().trimmed().toStdString();
    s->lastName  = stuLastEdit->text().trimmed().toStdString();
    s->age       = stuAgeSpin->value();
    s->gender    = stuGenderCombo->currentText().toStdString();
    s->course    = stuCourseEdit->text().trimmed().toStdString();
    s->yearLevel = stuYearSpin->value();
    s->section   = stuSectionEdit->text().trimmed().toStdString();

    fileManager.saveStudents(studentList);
    refreshStudentTable(studentList.getAllStudents());
    refreshKPIStats();

    statusBar()->showMessage("Updated student " + QString::fromStdString(s->studentID) + ".");
    showToast("Updated " + QString::fromStdString(s->firstName + " " + s->lastName)
              + " (" + QString::fromStdString(s->studentID) + ").");
}

void MainWindow::onDeleteStudent() {
    std::string id = stuIdEdit->text().trimmed().toStdString();
    if (!studentList.searchByID(id)) {
        QMessageBox::critical(this, "Not Found", "Student ID does not exist.");
        return;
    }

    auto reply = QMessageBox::question(this, "Confirm Deletion",
                                       "Are you sure you want to delete Student ID '" + QString::fromStdString(id) + "' and all associated grades?",
                                       QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        studentList.deleteByID(id);
        grades.erase(std::remove_if(grades.begin(), grades.end(),
                     [&](const Grade& g) { return g.studentID == id; }), grades.end());

        saveAllData();
        refreshStudentTable(studentList.getAllStudents());
        refreshGradeTable();
        refreshKPIStats();
        showToast("Student record deleted.");
    }
}

void MainWindow::onSearchStudent() {
    std::string q = stuSearchEdit->text().trimmed().toStdString();
    if (q.empty()) {
        refreshStudentTable(studentList.getAllStudents());
        return;
    }

    Student* exact = studentList.searchByID(q);
    if (exact) {
        refreshStudentTable({*exact});
        return;
    }

    auto matches = studentList.searchByName(q);
    if (matches.empty()) {
        QMessageBox::information(this, "No Results", "No matching student records found.");
    }
    refreshStudentTable(matches);
}

void MainWindow::onSortByID() {
    studentList.sortByID();
    refreshStudentTable(studentList.getAllStudents());
    statusBar()->showMessage("Students sorted by Student ID.");
}

void MainWindow::onSortByName() {
    studentList.sortByName();
    refreshStudentTable(studentList.getAllStudents());
    statusBar()->showMessage("Students sorted alphabetically by Last Name.");
}

void MainWindow::onStudentTableClicked(int row, int) {
    std::string id = studentTable->item(row, 0)->text().toStdString();
    Student* s = studentList.searchByID(id);
    if (s) {
        stuIdEdit->setText(QString::fromStdString(s->studentID));
        stuFirstEdit->setText(QString::fromStdString(s->firstName));
        stuLastEdit->setText(QString::fromStdString(s->lastName));
        stuAgeSpin->setValue(s->age);
        stuGenderCombo->setCurrentText(QString::fromStdString(s->gender));
        stuCourseEdit->setText(QString::fromStdString(s->course));
        stuYearSpin->setValue(s->yearLevel);
        stuSectionEdit->setText(QString::fromStdString(s->section));
        statusBar()->showMessage("Selected student: " + QString::fromStdString(s->studentID + " — " + s->firstName + " " + s->lastName));
    }
}

void MainWindow::onViewStudentProfile() {
    std::string id = stuIdEdit->text().trimmed().toStdString();
    Student* s = studentList.searchByID(id);
    if (!s) {
        QMessageBox::warning(this, "Not Found", "Select or enter a valid Student ID first.");
        return;
    }

    QString profile = QString(
        "====================================\n"
        "         STUDENT PROFILE            \n"
        "====================================\n"
        "Student ID : %1\n"
        "Full Name  : %2 %3\n"
        "Age        : %4\n"
        "Gender     : %5\n"
        "Course     : %6\n"
        "Year & Sec : Year %7 - %8\n"
        "===================================="
    ).arg(QString::fromStdString(s->studentID), QString::fromStdString(s->firstName),
          QString::fromStdString(s->lastName)).arg(s->age)
     .arg(QString::fromStdString(s->gender), QString::fromStdString(s->course))
     .arg(s->yearLevel).arg(QString::fromStdString(s->section));

    QMessageBox::information(this, "Student Profile", profile);
}

void MainWindow::refreshStudentTable(const std::vector<Student>& data) {
    studentTable->setRowCount(0);
    for (const auto& s : data) {
        int r = studentTable->rowCount();
        studentTable->insertRow(r);
        studentTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(s.studentID)));
        studentTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(s.firstName)));
        studentTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(s.lastName)));
        studentTable->setItem(r, 3, new QTableWidgetItem(QString::number(s.age)));
        studentTable->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(s.gender)));
        studentTable->setItem(r, 5, new QTableWidgetItem(QString::fromStdString(s.course)));
        studentTable->setItem(r, 6, new QTableWidgetItem(QString("%1-%2").arg(s.yearLevel).arg(QString::fromStdString(s.section))));
    }
}

// ==========================================
// TAB 2: Subject Management & Assignment
// ==========================================
QWidget* MainWindow::createSubjectTab() {
    QWidget *tab = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout(tab);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(14);

    QVBoxLayout *leftCol = new QVBoxLayout();
    leftCol->setSpacing(10);

    QGroupBox *subGroup = new QGroupBox("Subject Details");
    subGroup->setFixedWidth(345);
    QFormLayout *subForm = new QFormLayout(subGroup);
    subForm->setSpacing(8);

    subCodeEdit = new QLineEdit();
    subNameEdit = new QLineEdit();
    subDescEdit = new QLineEdit();
    subUnitsSpin = new QSpinBox(); subUnitsSpin->setRange(1, 10); subUnitsSpin->setValue(3);

    subForm->addRow("Subject Code:", subCodeEdit);
    subForm->addRow("Subject Name:", subNameEdit);
    subForm->addRow("Description:", subDescEdit);
    subForm->addRow("Units:", subUnitsSpin);

    QPushButton *addSubBtn = new QPushButton("Add Subject");
    addSubBtn->setObjectName("primaryBtn");
    QPushButton *updSubBtn = new QPushButton("Update Subject");
    QPushButton *delSubBtn = new QPushButton("Delete Subject");
    delSubBtn->setObjectName("dangerBtn");

    subForm->addRow(addSubBtn);
    subForm->addRow(updSubBtn);
    subForm->addRow(delSubBtn);

    connect(addSubBtn, &QPushButton::clicked, this, &MainWindow::onAddSubject);
    connect(updSubBtn, &QPushButton::clicked, this, &MainWindow::onUpdateSubject);
    connect(delSubBtn, &QPushButton::clicked, this, &MainWindow::onDeleteSubject);

    QGroupBox *assignGroup = new QGroupBox("Assign Subject to Student");
    assignGroup->setFixedWidth(345);
    QFormLayout *assignForm = new QFormLayout(assignGroup);
    assignForm->setSpacing(8);

    assignStuIdEdit = new QLineEdit();
    assignSubCodeEdit = new QLineEdit();
    QPushButton *assignBtn = new QPushButton("Assign Subject");
    assignBtn->setObjectName("accentBtn");

    assignForm->addRow("Student ID:", assignStuIdEdit);
    assignForm->addRow("Subject Code:", assignSubCodeEdit);
    assignForm->addRow(assignBtn);

    connect(assignBtn, &QPushButton::clicked, this, &MainWindow::onAssignSubjectToStudent);

    leftCol->addWidget(subGroup);
    leftCol->addWidget(assignGroup);
    leftCol->addStretch();

    QVBoxLayout *rightCol = new QVBoxLayout();
    rightCol->setSpacing(10);

    QHBoxLayout *searchRow = new QHBoxLayout();
    subSearchEdit = new QLineEdit();
    subSearchEdit->setPlaceholderText("Search by Subject Code...");
    QPushButton *searchSubBtn = new QPushButton("Search");
    searchSubBtn->setObjectName("primaryBtn");
    QPushButton *showAllSubBtn = new QPushButton("Show All");

    searchRow->addWidget(subSearchEdit);
    searchRow->addWidget(searchSubBtn);
    searchRow->addWidget(showAllSubBtn);

    connect(searchSubBtn, &QPushButton::clicked, this, &MainWindow::onSearchSubject);
    connect(showAllSubBtn, &QPushButton::clicked, this, [this]() {
        subSearchEdit->clear();
        refreshSubjectTable(subjects);
    });

    subjectTable = new QTableWidget(0, 4);
    subjectTable->setHorizontalHeaderLabels({"Subject Code", "Subject Name", "Description", "Units"});
    subjectTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    subjectTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    subjectTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    subjectTable->setAlternatingRowColors(true);
    subjectTable->verticalHeader()->setVisible(false);
    subjectTable->verticalHeader()->setDefaultSectionSize(32);

    connect(subjectTable, &QTableWidget::cellClicked, this, &MainWindow::onSubjectTableClicked);

    rightCol->addLayout(searchRow);
    rightCol->addWidget(subjectTable);

    layout->addLayout(leftCol);
    layout->addLayout(rightCol);
    return tab;
}

Subject* MainWindow::findSubjectByCode(const std::string& code) {
    for (auto& sub : subjects) {
        if (sub.subjectCode == code) return &sub;
    }
    return nullptr;
}

void MainWindow::onAddSubject() {
    std::string code = subCodeEdit->text().trimmed().toStdString();
    std::string name = subNameEdit->text().trimmed().toStdString();
    std::string desc = subDescEdit->text().trimmed().toStdString();
    int units = subUnitsSpin->value();

    if (code.empty() || name.empty()) {
        QMessageBox::warning(this, "Validation", "Subject Code and Name are required.");
        return;
    }
    if (findSubjectByCode(code) != nullptr) {
        QMessageBox::critical(this, "Duplicate", "Subject Code already exists!");
        return;
    }

    subjects.emplace_back(code, name, desc, units);
    fileManager.saveSubjects(subjects);
    refreshSubjectTable(subjects);
    refreshKPIStats();
    showToast("Subject " + QString::fromStdString(code) + " added.");
}

void MainWindow::onUpdateSubject() {
    std::string code = subCodeEdit->text().trimmed().toStdString();
    Subject* sub = findSubjectByCode(code);
    if (!sub) {
        QMessageBox::critical(this, "Not Found", "Subject Code does not exist.");
        return;
    }
    sub->subjectName = subNameEdit->text().trimmed().toStdString();
    sub->description = subDescEdit->text().trimmed().toStdString();
    sub->units = subUnitsSpin->value();

    for (auto& g : grades) {
        if (g.subjectCode == code) g.units = sub->units;
    }

    fileManager.saveSubjects(subjects);
    fileManager.saveGrades(grades);
    refreshSubjectTable(subjects);
    refreshGradeTable();
    refreshKPIStats();
    showToast("Subject " + QString::fromStdString(code) + " updated.");
}

void MainWindow::onDeleteSubject() {
    std::string code = subCodeEdit->text().trimmed().toStdString();
    auto it = std::find_if(subjects.begin(), subjects.end(), [&](const Subject& s) { return s.subjectCode == code; });
    if (it == subjects.end()) {
        QMessageBox::critical(this, "Not Found", "Subject Code does not exist.");
        return;
    }
    subjects.erase(it);
    fileManager.saveSubjects(subjects);
    refreshSubjectTable(subjects);
    refreshKPIStats();
    showToast("Subject deleted.");
}

void MainWindow::onSearchSubject() {
    std::string code = subSearchEdit->text().trimmed().toStdString();
    Subject* sub = findSubjectByCode(code);
    if (!sub) {
        QMessageBox::information(this, "Not Found", "No subject found with that code.");
        return;
    }
    refreshSubjectTable({*sub});
}

void MainWindow::onAssignSubjectToStudent() {
    std::string stuID = assignStuIdEdit->text().trimmed().toStdString();
    std::string subCode = assignSubCodeEdit->text().trimmed().toStdString();

    if (!studentList.searchByID(stuID)) {
        QMessageBox::critical(this, "Error", "Student ID does not exist.");
        return;
    }
    Subject* sub = findSubjectByCode(subCode);
    if (!sub) {
        QMessageBox::critical(this, "Error", "Subject Code does not exist.");
        return;
    }

    for (const auto& g : grades) {
        if (g.studentID == stuID && g.subjectCode == subCode) {
            QMessageBox::warning(this, "Already Enrolled", "Student is already enrolled in this subject.");
            return;
        }
    }

    grades.emplace_back(stuID, subCode, 0.0, sub->units);
    fileManager.saveGrades(grades);
    refreshGradeTable();
    refreshKPIStats();
    showToast("Enrolled " + QString::fromStdString(stuID) + " in " + QString::fromStdString(subCode) + ".");
}

void MainWindow::onSubjectTableClicked(int row, int) {
    subCodeEdit->setText(subjectTable->item(row, 0)->text());
    subNameEdit->setText(subjectTable->item(row, 1)->text());
    subDescEdit->setText(subjectTable->item(row, 2)->text());
    subUnitsSpin->setValue(subjectTable->item(row, 3)->text().toInt());
    assignSubCodeEdit->setText(subjectTable->item(row, 0)->text());
}

void MainWindow::refreshSubjectTable(const std::vector<Subject>& data) {
    subjectTable->setRowCount(0);
    for (const auto& s : data) {
        int r = subjectTable->rowCount();
        subjectTable->insertRow(r);
        subjectTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(s.subjectCode)));
        subjectTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(s.subjectName)));
        subjectTable->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(s.description)));
        subjectTable->setItem(r, 3, new QTableWidgetItem(QString::number(s.units)));
    }
}

// ==========================================
// TAB 3: Grade Management & GWA Calculator
// ==========================================
QWidget* MainWindow::createGradeTab() {
    QWidget *tab = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout(tab);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(14);

    QVBoxLayout *leftPanel = new QVBoxLayout();
    leftPanel->setSpacing(10);

    QGroupBox *gradeFormGroup = new QGroupBox("Record / Modify Student Grade");
    gradeFormGroup->setFixedWidth(345);
    QFormLayout *form = new QFormLayout(gradeFormGroup);
    form->setSpacing(8);

    gradeStuIdEdit = new QLineEdit();
    gradeSubCodeEdit = new QLineEdit();
    gradeValueSpin = new QDoubleSpinBox();
    gradeValueSpin->setRange(1.00, 5.00);
    gradeValueSpin->setSingleStep(0.25);
    gradeValueSpin->setValue(1.50);

    QLabel *policyNote = new QLabel("Scale: 1.00 (Highest) to 3.00 (Passed). Above 3.00 = Failed.");
    policyNote->setObjectName("appSubtitle");
    policyNote->setWordWrap(true);

    form->addRow("Student ID:", gradeStuIdEdit);
    form->addRow("Subject Code:", gradeSubCodeEdit);
    form->addRow("Final Grade:", gradeValueSpin);
    form->addRow(policyNote);

    QPushButton *saveGradeBtn = new QPushButton("Save / Update Grade");
    saveGradeBtn->setObjectName("primaryBtn");
    QPushButton *delGradeBtn = new QPushButton("Delete Grade Record");
    delGradeBtn->setObjectName("dangerBtn");

    form->addRow(saveGradeBtn);
    form->addRow(delGradeBtn);

    connect(saveGradeBtn, &QPushButton::clicked, this, &MainWindow::onSaveOrUpdateGrade);
    connect(delGradeBtn, &QPushButton::clicked, this, &MainWindow::onDeleteGrade);

    QGroupBox *gwaBox = new QGroupBox("GWA Summary");
    gwaBox->setFixedWidth(345);
    QVBoxLayout *gwaLayout = new QVBoxLayout(gwaBox);
    gwaDisplayLabel = new QLabel("GWA: N/A");
    gwaDisplayLabel->setStyleSheet("font-size: 20px; font-weight: 700; color: #0f172a;");
    statusDisplayLabel = new QLabel("Status: Filter by Student ID to compute");
    statusDisplayLabel->setStyleSheet("font-size: 13px; font-weight: 600; color: #64748b;");

    gwaMeter = new QProgressBar();
    gwaMeter->setObjectName("gwaMeter");
    gwaMeter->setRange(0, 100);
    gwaMeter->setValue(0);
    gwaMeter->setTextVisible(false);
    gwaMeter->setFixedHeight(10);
    gwaMeter->setProperty("state", "idle");

    gwaLayout->addWidget(gwaDisplayLabel);
    gwaLayout->addWidget(gwaMeter);
    gwaLayout->addWidget(statusDisplayLabel);

    leftPanel->addWidget(gradeFormGroup);
    leftPanel->addWidget(gwaBox);
    leftPanel->addStretch();

    QVBoxLayout *rightPanel = new QVBoxLayout();
    rightPanel->setSpacing(10);

    QHBoxLayout *filterBar = new QHBoxLayout();
    gradeFilterStuIdEdit = new QLineEdit();
    gradeFilterStuIdEdit->setPlaceholderText("Enter Student ID to filter & compute GWA...");
    QPushButton *filterBtn = new QPushButton("Compute GWA");
    filterBtn->setObjectName("accentBtn");
    QPushButton *allGradesBtn = new QPushButton("Show All");

    filterBar->addWidget(gradeFilterStuIdEdit);
    filterBar->addWidget(filterBtn);
    filterBar->addWidget(allGradesBtn);

    connect(filterBtn, &QPushButton::clicked, this, &MainWindow::onFilterGradesByStudent);
    connect(allGradesBtn, &QPushButton::clicked, this, [this]() {
        gradeFilterStuIdEdit->clear();
        refreshGradeTable();
        gwaDisplayLabel->setText("GWA: N/A");
        statusDisplayLabel->setText("Status: Filter by Student ID to compute");
        statusDisplayLabel->setStyleSheet("font-size: 13px; font-weight: 600; color: #64748b;");
        setGwaMeter(0, "idle");
    });

    gradeTable = new QTableWidget(0, 5);
    gradeTable->setHorizontalHeaderLabels({"Student ID", "Subject Code", "Units", "Grade", "Remarks"});
    gradeTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    gradeTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    gradeTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    gradeTable->setAlternatingRowColors(true);
    gradeTable->verticalHeader()->setVisible(false);
    gradeTable->verticalHeader()->setDefaultSectionSize(32);

    connect(gradeTable, &QTableWidget::cellClicked, this, &MainWindow::onGradeTableClicked);

    rightPanel->addLayout(filterBar);
    rightPanel->addWidget(gradeTable);

    layout->addLayout(leftPanel);
    layout->addLayout(rightPanel);
    return tab;
}

void MainWindow::onSaveOrUpdateGrade() {
    std::string stuID = gradeStuIdEdit->text().trimmed().toStdString();
    std::string subCode = gradeSubCodeEdit->text().trimmed().toStdString();
    double val = gradeValueSpin->value();

    if (!studentList.searchByID(stuID)) {
        QMessageBox::critical(this, "Error", "Student ID does not exist.");
        return;
    }
    Subject* sub = findSubjectByCode(subCode);
    if (!sub) {
        QMessageBox::critical(this, "Error", "Subject Code does not exist.");
        return;
    }

    bool updated = false;
    for (auto& g : grades) {
        if (g.studentID == stuID && g.subjectCode == subCode) {
            g.gradeValue = val;
            g.units = sub->units;
            updated = true;
            break;
        }
    }

    if (!updated) {
        grades.emplace_back(stuID, subCode, val, sub->units);
    }

    fileManager.saveGrades(grades);
    refreshKPIStats();
    gradeFilterStuIdEdit->setText(QString::fromStdString(stuID));
    onFilterGradesByStudent();
    showToast("Grade saved — GWA recalculated.");
}

void MainWindow::onDeleteGrade() {
    std::string stuID = gradeStuIdEdit->text().trimmed().toStdString();
    std::string subCode = gradeSubCodeEdit->text().trimmed().toStdString();

    auto it = std::find_if(grades.begin(), grades.end(), [&](const Grade& g) {
        return g.studentID == stuID && g.subjectCode == subCode;
    });

    if (it == grades.end()) {
        QMessageBox::warning(this, "Not Found", "Grade record not found.");
        return;
    }

    grades.erase(it);
    fileManager.saveGrades(grades);
    refreshKPIStats();
    refreshGradeTable(gradeFilterStuIdEdit->text().trimmed().toStdString());
    showToast("Grade record removed.");
}

void MainWindow::onGradeTableClicked(int row, int) {
    gradeStuIdEdit->setText(gradeTable->item(row, 0)->text());
    gradeSubCodeEdit->setText(gradeTable->item(row, 1)->text());
    double g = gradeTable->item(row, 3)->text().toDouble();
    if (g >= 1.0) gradeValueSpin->setValue(g);
}

// Part 4.8: GWA Formula = Sum(Grade * Units) / Sum(Units)
double MainWindow::computeGWA(const std::string& studentID, int& totalUnits, int& gradedSubjects) {
    double totalWeightedPoints = 0.0;
    totalUnits = 0;
    gradedSubjects = 0;

    for (const auto& g : grades) {
        if (g.studentID == studentID && g.gradeValue > 0.0) {
            totalWeightedPoints += (g.gradeValue * g.units);
            totalUnits += g.units;
            gradedSubjects++;
        }
    }

    if (totalUnits == 0) return 0.0;
    return totalWeightedPoints / totalUnits;
}

void MainWindow::onFilterGradesByStudent() {
    std::string stuID = gradeFilterStuIdEdit->text().trimmed().toStdString();
    refreshGradeTable(stuID);

    int totalUnits = 0, gradedCount = 0;
    double gwa = computeGWA(stuID, totalUnits, gradedCount);

    if (gradedCount == 0) {
        gwaDisplayLabel->setText("GWA: N/A");
        statusDisplayLabel->setText("Status: No graded subjects found");
        statusDisplayLabel->setStyleSheet("font-size: 13px; font-weight: 600; color: #64748b;");
        setGwaMeter(0, "idle");
        return;
    }

    // The meter fills from the live grade: 1.00 = full bar, 5.00 = empty.
    const int percent = qBound(0, static_cast<int>(qRound((5.00 - gwa) / 4.00 * 100.0)), 100);

    gwaDisplayLabel->setText(QString("GWA: %1").arg(gwa, 0, 'f', 2));
    if (gwa <= 3.00) {
        statusDisplayLabel->setText(QString("Status: PASSED (%1 units)").arg(totalUnits));
        statusDisplayLabel->setStyleSheet("font-size: 13px; font-weight: 700; color: #0f766e;");
        setGwaMeter(percent, "pass");
    } else {
        statusDisplayLabel->setText(QString("Status: FAILED (%1 units)").arg(totalUnits));
        statusDisplayLabel->setStyleSheet("font-size: 13px; font-weight: 700; color: #dc2626;");
        setGwaMeter(percent, "fail");
    }
}

void MainWindow::refreshGradeTable(const std::string& filterStudentID) {
    gradeTable->setRowCount(0);
    for (const auto& g : grades) {
        if (!filterStudentID.empty() && g.studentID != filterStudentID) continue;

        int r = gradeTable->rowCount();
        gradeTable->insertRow(r);

        QString remark;
        QColor remarkColor("#475569");
        if (g.gradeValue <= 0.0) {
            remark = "Enrolled";
            remarkColor = QColor("#2563eb");
        } else if (g.gradeValue <= 3.00) {
            remark = "Passed";
            remarkColor = QColor("#0f766e");
        } else {
            remark = "Failed";
            remarkColor = QColor("#dc2626");
        }

        gradeTable->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(g.studentID)));
        gradeTable->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(g.subjectCode)));
        gradeTable->setItem(r, 2, new QTableWidgetItem(QString::number(g.units)));
        gradeTable->setItem(r, 3, new QTableWidgetItem(g.gradeValue > 0.0 ? QString::number(g.gradeValue, 'f', 2) : "Pending"));

        QTableWidgetItem *remarkItem = new QTableWidgetItem(remark);
        remarkItem->setForeground(QBrush(remarkColor));
        QFont f = remarkItem->font();
        f.setBold(true);
        remarkItem->setFont(f);
        gradeTable->setItem(r, 4, remarkItem);
    }
}

// ==========================================
// TAB 4: Report Card Generation (Part 6)
// ==========================================
QWidget* MainWindow::createReportTab() {
    QWidget *tab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(tab);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(12);

    QGroupBox *ctrlBox = new QGroupBox("Report Card Lookup & Export");
    QHBoxLayout *ctrlLayout = new QHBoxLayout(ctrlBox);

    reportStuIdEdit = new QLineEdit();
    reportStuIdEdit->setPlaceholderText("Enter Student ID (e.g., 25050300)...");
    reportStuIdEdit->setFixedWidth(260);

    QPushButton *genBtn = new QPushButton("Generate Report Card");
    genBtn->setObjectName("primaryBtn");

    QPushButton *expBtn = new QPushButton("Export to .TXT");
    expBtn->setObjectName("accentBtn");

    ctrlLayout->addWidget(new QLabel("Student ID:"));
    ctrlLayout->addWidget(reportStuIdEdit);
    ctrlLayout->addWidget(genBtn);
    ctrlLayout->addWidget(expBtn);
    ctrlLayout->addStretch();

    connect(genBtn, &QPushButton::clicked, this, &MainWindow::onGenerateReportCard);
    connect(expBtn, &QPushButton::clicked, this, &MainWindow::onExportReportCard);

    reportCardDisplay = new QTextEdit();
    reportCardDisplay->setObjectName("reportBox");
    reportCardDisplay->setReadOnly(true);
    reportCardDisplay->setPlaceholderText("Enter a Student ID above and click 'Generate Report Card' to preview...");

    layout->addWidget(ctrlBox);
    layout->addWidget(reportCardDisplay);
    return tab;
}

void MainWindow::onGenerateReportCard() {
    std::string sID = reportStuIdEdit->text().trimmed().toStdString();
    Student *s = studentList.searchByID(sID);
    if (!s) {
        QMessageBox::warning(this, "Not Found", "Student ID '" + QString::fromStdString(sID) + "' was not found.");
        return;
    }

    std::ostringstream oss;
    oss << "====================================================================\n"
        << "                      OFFICIAL STUDENT REPORT CARD                  \n"
        << "====================================================================\n"
        << "Student ID   : " << s->studentID << "\n"
        << "Student Name : " << s->firstName << " " << s->lastName << "\n"
        << "Course       : " << s->course << "\n"
        << "Year & Sec   : Year " << s->yearLevel << " - " << s->section << "\n"
        << "--------------------------------------------------------------------\n"
        << std::left << std::setw(12) << "Code"
        << std::setw(26) << "Subject Name"
        << std::setw(8)  << "Units"
        << std::setw(10) << "Grade"
        << "Remarks\n"
        << "--------------------------------------------------------------------\n";

    int enrolledCount = 0;
    for (const auto& g : grades) {
        if (g.studentID == sID) {
            enrolledCount++;
            Subject *sub = findSubjectByCode(g.subjectCode);
            std::string subName = sub ? sub->subjectName : "Unknown Subject";
            std::string gradeStr = (g.gradeValue > 0.0) ? ([&]() {
                std::ostringstream gs;
                gs << std::fixed << std::setprecision(2) << g.gradeValue;
                return gs.str();
            })() : "Pending";

            std::string remark = (g.gradeValue <= 0.0) ? "Enrolled" : ((g.gradeValue <= 3.00) ? "Passed" : "Failed");

            oss << std::left << std::setw(12) << g.subjectCode
                << std::setw(26) << subName.substr(0, 24)
                << std::setw(8)  << g.units
                << std::setw(10) << gradeStr
                << remark << "\n";
        }
    }

    if (enrolledCount == 0) {
        oss << "No subjects or grades recorded for this student.\n";
    }

    int totalUnits = 0, gradedSubjects = 0;
    double gwa = computeGWA(sID, totalUnits, gradedSubjects);

    oss << "--------------------------------------------------------------------\n"
        << "Total Graded Units : " << totalUnits << "\n";
    if (gradedSubjects > 0) {
        oss << "General Weighted Avg: " << std::fixed << std::setprecision(2) << gwa << "\n"
            << "Academic Status     : " << ((gwa <= 3.00) ? "PASSED" : "FAILED") << "\n";
    } else {
        oss << "General Weighted Avg: N/A\n"
            << "Academic Status     : Pending Grades\n";
    }
    oss << "====================================================================\n";

    reportCardDisplay->setText(QString::fromStdString(oss.str()));
}

void MainWindow::onExportReportCard() {
    if (reportCardDisplay->toPlainText().trimmed().isEmpty()) {
        onGenerateReportCard();
        if (reportCardDisplay->toPlainText().trimmed().isEmpty()) return;
    }

    QString defaultName = reportStuIdEdit->text().trimmed() + "_ReportCard.txt";
    QString filePath = QFileDialog::getSaveFileName(this, "Export Report Card", defaultName, "Text Files (*.txt)");
    if (filePath.isEmpty()) return;

    if (fileManager.exportReportCard(filePath.toStdString(),
                                     reportCardDisplay->toPlainText().toStdString())) {
        statusBar()->showMessage("Report card exported to " + filePath);
        showToast("Report card exported successfully.");
    } else {
        QMessageBox::critical(this, "Error", "Could not save report card file.");
    }
}

// ==========================================
// Live UI helpers: counters, tab fades, GWA meter, toast
// ==========================================
void MainWindow::animateCounter(QLabel *label, double target, int decimals) {
    if (!label) return;

    const auto running = label->findChildren<QVariantAnimation *>(QString(), Qt::FindDirectChildrenOnly);
    for (QVariantAnimation *anim : running) anim->stop();

    const double from = label->property("numValue").toDouble();
    if (qFuzzyCompare(from + 1.0, target + 1.0)) {
        label->setText(QString::number(target, 'f', decimals));
        label->setProperty("numValue", target);
        return;
    }

    QVariantAnimation *anim = new QVariantAnimation(label);
    anim->setDuration(650);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->setStartValue(from);
    anim->setEndValue(target);

    connect(anim, &QVariantAnimation::valueChanged, label, [label, decimals](const QVariant &value) {
        label->setText(QString::number(value.toDouble(), 'f', decimals));
    });
    connect(anim, &QVariantAnimation::finished, label, [label, target, decimals]() {
        label->setProperty("numValue", target);
        label->setText(QString::number(target, 'f', decimals));
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::animateTabSwitch(int index) {
    QWidget *page = (tabWidget && index >= 0) ? tabWidget->widget(index) : nullptr;
    if (!page) return;

    QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(page);
    effect->setOpacity(0.15);
    page->setGraphicsEffect(effect);

    QPropertyAnimation *fade = new QPropertyAnimation(effect, "opacity", page);
    fade->setDuration(240);
    fade->setStartValue(0.15);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    connect(fade, &QPropertyAnimation::finished, page, [page]() {
        page->setGraphicsEffect(nullptr);
    });
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::setGwaMeter(int percent, const QString &state) {
    if (!gwaMeter) return;

    percent = qBound(0, percent, 100);
    gwaMeter->setProperty("state", state);
    gwaMeter->style()->unpolish(gwaMeter);
    gwaMeter->style()->polish(gwaMeter);

    QPropertyAnimation *anim = new QPropertyAnimation(gwaMeter, "value", this);
    anim->setDuration(560);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->setStartValue(gwaMeter->value());
    anim->setEndValue(percent);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::showToast(const QString &message) {
    if (!toastLabel) {
        toastLabel = new QLabel(this);
        toastLabel->setObjectName("toast");
        toastLabel->setAlignment(Qt::AlignCenter);
        toastLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

        toastEffect = new QGraphicsOpacityEffect(toastLabel);
        toastEffect->setOpacity(0.0);
        toastLabel->setGraphicsEffect(toastEffect);

        toastTimer = new QTimer(this);
        toastTimer->setSingleShot(true);
        connect(toastTimer, &QTimer::timeout, this, [this]() {
            QPropertyAnimation *fadeOut = new QPropertyAnimation(toastEffect, "opacity", this);
            fadeOut->setDuration(420);
            fadeOut->setStartValue(toastEffect->opacity());
            fadeOut->setEndValue(0.0);
            connect(fadeOut, &QPropertyAnimation::finished, toastLabel, &QWidget::hide);
            fadeOut->start(QAbstractAnimation::DeleteWhenStopped);
        });
    }

    toastLabel->setText(message);
    toastLabel->adjustSize();
    toastLabel->move(qMax(16, (width() - toastLabel->width()) / 2),
                     qMax(16, height() - toastLabel->height() - 58));
    toastLabel->show();
    toastLabel->raise();

    QPropertyAnimation *fadeIn = new QPropertyAnimation(toastEffect, "opacity", this);
    fadeIn->setDuration(240);
    fadeIn->setStartValue(toastEffect->opacity());
    fadeIn->setEndValue(0.96);
    fadeIn->start(QAbstractAnimation::DeleteWhenStopped);

    toastTimer->start(2600);
}