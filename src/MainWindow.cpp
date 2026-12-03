#include "MainWindow.h"

#include "AvlTree.h"
#include "BTree.h"
#include "RedBlackTree.h"
#include "SplayTree.h"
#include "Treap.h"
#include "TreeCanvas.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QPalette>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>

namespace
{
constexpr int minimumKey = -100000;
constexpr int maximumKey = 100000;
constexpr int maximumKeyCount = maximumKey - minimumKey + 1;
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), randomGenerator_(std::random_device{}())
{
    createTrees();
    createInterface();
    updateVisualization(QStringLiteral("Добавьте первый ключ, чтобы построить дерево."));
}

void MainWindow::createTrees()
{
    treeNames_ = {
        QStringLiteral("AVL-дерево"),
        QStringLiteral("Красно-чёрное дерево"),
        QStringLiteral("Treap · декартово"),
        QStringLiteral("Splay-дерево"),
        QStringLiteral("B-дерево")
    };

    treeDescriptions_ = {
        QStringLiteral("Самобалансирующееся двоичное дерево. Разница высот поддеревьев не превышает 1."),
        QStringLiteral("Двоичное дерево с цветовыми правилами и поворотами, поддерживающими баланс."),
        QStringLiteral("Декартово дерево: порядок по ключу и приоритету одновременно."),
        QStringLiteral("При обращении к узлу он поднимается к корню серией поворотов."),
        QStringLiteral("Сбалансированное дерево поиска с несколькими ключами в одной вершине.")
    };

    trees_.push_back(std::make_unique<AvlTree>());
    trees_.push_back(std::make_unique<RedBlackTree>());
    trees_.push_back(std::make_unique<Treap>());
    trees_.push_back(std::make_unique<SplayTree>());
    trees_.push_back(std::make_unique<BTree>());
}

void MainWindow::createInterface()
{
    setWindowTitle(QStringLiteral("TreeLab — визуализация деревьев поиска"));
    setMinimumSize(1100, 720);
    resize(1440, 900);

    QWidget* centralWidget = new QWidget(this);
    centralWidget->setObjectName(QStringLiteral("centralWidget"));

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(26, 22, 26, 20);
    mainLayout->setSpacing(16);

    QHBoxLayout* headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(18);

    QVBoxLayout* headingLayout = new QVBoxLayout();
    headingLayout->setSpacing(3);

    QLabel* eyebrowLabel = new QLabel(QStringLiteral("DATA STRUCTURES  /  INTERACTIVE LAB"), centralWidget);
    eyebrowLabel->setObjectName(QStringLiteral("eyebrowLabel"));

    QLabel* titleLabel = new QLabel(QStringLiteral("Деревья поиска"), centralWidget);
    titleLabel->setObjectName(QStringLiteral("titleLabel"));

    QLabel* subtitleLabel = new QLabel(
        QStringLiteral("Одна коллекция ключей — пять способов организации данных"), centralWidget);
    subtitleLabel->setObjectName(QStringLiteral("subtitleLabel"));

    headingLayout->addWidget(eyebrowLabel);
    headingLayout->addWidget(titleLabel);
    headingLayout->addWidget(subtitleLabel);
    headerLayout->addLayout(headingLayout, 1);

    QFrame* countCard = new QFrame(centralWidget);
    countCard->setObjectName(QStringLiteral("countCard"));
    QVBoxLayout* countLayout = new QVBoxLayout(countCard);
    countLayout->setContentsMargins(18, 10, 18, 10);
    countLayout->setSpacing(1);

    QLabel* countCaption = new QLabel(QStringLiteral("ОБЩАЯ КОЛЛЕКЦИЯ"), countCard);
    countCaption->setObjectName(QStringLiteral("countCaption"));
    countLabel_ = new QLabel(QStringLiteral("0 ключей"), countCard);
    countLabel_->setObjectName(QStringLiteral("countValue"));
    countLayout->addWidget(countCaption);
    countLayout->addWidget(countLabel_);
    headerLayout->addWidget(countCard, 0, Qt::AlignVCenter);

    mainLayout->addLayout(headerLayout);

    QFrame* controlPanel = new QFrame(centralWidget);
    controlPanel->setObjectName(QStringLiteral("controlPanel"));
    QVBoxLayout* panelLayout = new QVBoxLayout(controlPanel);
    panelLayout->setContentsMargins(18, 15, 18, 15);
    panelLayout->setSpacing(12);

    QHBoxLayout* controlsLayout = new QHBoxLayout();
    controlsLayout->setSpacing(9);

    QLabel* structureCaption = new QLabel(QStringLiteral("СТРУКТУРА"), controlPanel);
    structureCaption->setObjectName(QStringLiteral("fieldCaption"));
    treeSelector_ = new QComboBox(controlPanel);
    treeSelector_->setObjectName(QStringLiteral("treeSelector"));
    treeSelector_->setMinimumWidth(225);
    for (const QString& treeName : treeNames_)
    {
        treeSelector_->addItem(treeName);
        treeSelector_->setItemData(treeSelector_->count() - 1, QColor(QStringLiteral("#FFEAF4")),
                                   Qt::ForegroundRole);
    }

    QPalette selectorPalette = treeSelector_->palette();
    selectorPalette.setColor(QPalette::Text, QColor(QStringLiteral("#FFEAF4")));
    selectorPalette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#FFEAF4")));
    selectorPalette.setColor(QPalette::WindowText, QColor(QStringLiteral("#FFEAF4")));
    selectorPalette.setColor(QPalette::Base, QColor(QStringLiteral("#241925")));
    selectorPalette.setColor(QPalette::Window, QColor(QStringLiteral("#241925")));
    selectorPalette.setColor(QPalette::Highlight, QColor(QStringLiteral("#B93D7E")));
    selectorPalette.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#FFFFFF")));
    treeSelector_->setPalette(selectorPalette);
    treeSelector_->view()->setStyleSheet(QStringLiteral(
        "QAbstractItemView { background: #241925; color: #FFEAF4; "
        "selection-background-color: #A83270; selection-color: #FFFFFF; "
        "border: 1px solid #69405C; outline: 0; padding: 4px; }"));

    QFrame* firstDivider = new QFrame(controlPanel);
    firstDivider->setObjectName(QStringLiteral("divider"));
    firstDivider->setFrameShape(QFrame::VLine);

    keyInput_ = new QLineEdit(controlPanel);
    keyInput_->setObjectName(QStringLiteral("keyInput"));
    keyInput_->setPlaceholderText(QStringLiteral("Ключ: от -100000 до 100000"));
    keyInput_->setToolTip(QStringLiteral("Допустимый диапазон ключей: от -100000 до 100000"));
    keyInput_->setMaxLength(7);
    keyInput_->setValidator(new QIntValidator(minimumKey, maximumKey, keyInput_));
    keyInput_->setMinimumWidth(145);
    keyInput_->setMaximumWidth(185);

    QPushButton* insertButton = new QPushButton(QStringLiteral("＋  Вставить"), controlPanel);
    insertButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton* eraseButton = new QPushButton(QStringLiteral("−  Удалить"), controlPanel);
    eraseButton->setObjectName(QStringLiteral("secondaryButton"));

    QFrame* secondDivider = new QFrame(controlPanel);
    secondDivider->setObjectName(QStringLiteral("divider"));
    secondDivider->setFrameShape(QFrame::VLine);

    randomCountInput_ = new QSpinBox(controlPanel);
    randomCountInput_->setObjectName(QStringLiteral("randomCountInput"));
    randomCountInput_->setRange(1, 500);
    randomCountInput_->setValue(8);
    randomCountInput_->setPrefix(QStringLiteral("N  "));
    randomCountInput_->setToolTip(QStringLiteral("Сколько новых случайных ключей добавить"));

    QPushButton* randomButton = new QPushButton(QStringLiteral("✦  Случайные"), controlPanel);
    randomButton->setObjectName(QStringLiteral("secondaryButton"));
    QPushButton* clearButton = new QPushButton(QStringLiteral("Очистить всё"), controlPanel);
    clearButton->setObjectName(QStringLiteral("dangerButton"));
    QPushButton* fitButton = new QPushButton(QStringLiteral("Вписать"), controlPanel);
    fitButton->setObjectName(QStringLiteral("secondaryButton"));
    fitButton->setToolTip(QStringLiteral(
        "Подобрать масштаб и положение так, чтобы всё дерево целиком помещалось на холсте. "
        "Текущий зум и сдвиг будут заменены."));

    controlsLayout->addWidget(structureCaption);
    controlsLayout->addWidget(treeSelector_);
    controlsLayout->addWidget(firstDivider);
    controlsLayout->addWidget(keyInput_, 1);
    controlsLayout->addWidget(insertButton);
    controlsLayout->addWidget(eraseButton);
    controlsLayout->addWidget(secondDivider);
    controlsLayout->addWidget(randomCountInput_);
    controlsLayout->addWidget(randomButton);
    controlsLayout->addWidget(clearButton);
    controlsLayout->addWidget(fitButton);

    descriptionLabel_ = new QLabel(controlPanel);
    descriptionLabel_->setObjectName(QStringLiteral("descriptionLabel"));
    descriptionLabel_->setWordWrap(true);

    panelLayout->addLayout(controlsLayout);
    panelLayout->addWidget(descriptionLabel_);
    mainLayout->addWidget(controlPanel);

    treeCanvas_ = new TreeCanvas(centralWidget);
    treeCanvas_->setObjectName(QStringLiteral("treeCanvas"));
    mainLayout->addWidget(treeCanvas_, 1);

    QHBoxLayout* footerLayout = new QHBoxLayout();
    footerLayout->setContentsMargins(2, 0, 2, 0);

    statusLabel_ = new QLabel(centralWidget);
    statusLabel_->setObjectName(QStringLiteral("statusLabel"));
    statusLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);

    QLabel* helpLabel = new QLabel(
        QStringLiteral("КЛИК ПО ВЕРШИНЕ · УДАЛИТЬ     ПЕРЕТАСКИВАНИЕ · ЛКМ     МАСШТАБ · КОЛЁСИКО"),
        centralWidget);
    helpLabel->setObjectName(QStringLiteral("helpLabel"));
    footerLayout->addWidget(statusLabel_, 1);
    footerLayout->addWidget(helpLabel, 0, Qt::AlignRight);
    mainLayout->addLayout(footerLayout);

    setCentralWidget(centralWidget);

    setStyleSheet(QStringLiteral(
        "QMainWindow { background: #100B13; }"
        "QWidget#centralWidget { background: #100B13; }"
        "QLabel#eyebrowLabel { color: #C77B9F; font-size: 10px; font-weight: 700; letter-spacing: 2px; }"
        "QLabel#titleLabel { color: #FFF0F7; font-size: 29px; font-weight: 750; }"
        "QLabel#subtitleLabel { color: #B49AAA; font-size: 12px; }"
        "QFrame#countCard { background: #211724; border: 1px solid #4A2D43; border-radius: 14px; }"
        "QLabel#countCaption { color: #B28DA4; font-size: 9px; font-weight: 700; letter-spacing: 1.4px; }"
        "QLabel#countValue { color: #FF83BD; font-size: 19px; font-weight: 750; }"
        "QFrame#controlPanel { background: #1D1521; border: 1px solid #452A40; border-radius: 15px; }"
        "QLabel#fieldCaption { color: #C08BA8; font-size: 9px; font-weight: 750; letter-spacing: 1px; }"
        "QLabel#descriptionLabel { color: #B89BAE; font-size: 11px; padding-left: 1px; }"
        "QComboBox, QLineEdit, QSpinBox { background: #291D2C; border: 1px solid #56354F;"
        " border-radius: 9px; padding: 9px 11px; color: #FFEAF4; font-size: 11px; min-height: 18px; }"
        "QComboBox#treeSelector { color: #FFEAF4; background: #291D2C; }"
        "QComboBox#treeSelector::item { color: #FFEAF4; background: #241925; }"
        "QComboBox:focus, QLineEdit:focus, QSpinBox:focus { border: 1px solid #F06AAE; background: #302035; }"
        "QComboBox::drop-down { border: none; width: 25px; }"
        "QComboBox#treeSelector QAbstractItemView { background: #241925; color: #FFEAF4;"
        " selection-background-color: #A83270; selection-color: #FFFFFF; }"
        "QSpinBox { min-width: 62px; }"
        "QPushButton { border: none; border-radius: 9px; padding: 9px 13px; font-size: 11px; font-weight: 650; }"
        "QPushButton#primaryButton { color: #FFFFFF; background: #C93F85; }"
        "QPushButton#primaryButton:hover { background: #E6539C; }"
        "QPushButton#secondaryButton { color: #FFDCEC; background: #3A2639; border: 1px solid #62405A; }"
        "QPushButton#secondaryButton:hover { background: #51304A; }"
        "QPushButton#dangerButton { color: #FFC6D8; background: #482333; border: 1px solid #744052; }"
        "QPushButton#dangerButton:hover { background: #613044; }"
        "QFrame#divider { color: #4B3044; max-width: 1px; margin-left: 4px; margin-right: 4px; }"
        "QLabel#statusLabel { color: #E8B4CF; font-size: 11px; font-weight: 600; }"
        "QLabel#helpLabel { color: #A8899D; font-size: 9px; font-weight: 650; letter-spacing: 0.6px; }"
    ));

    connect(treeSelector_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int)
            {
                updateVisualization(QStringLiteral("Показано другое представление той же коллекции ключей."));
            });
    treeCanvas_->setNodeClickHandler([this](int key)
    {
        eraseKeyFromCanvas(key);
    });

    connect(insertButton, &QPushButton::clicked, this, [this]() { insertKey(); });
    connect(eraseButton, &QPushButton::clicked, this, [this]() { eraseKey(); });
    connect(randomButton, &QPushButton::clicked, this, [this]() { insertRandomKeys(); });
    connect(clearButton, &QPushButton::clicked, this, [this]() { clearAllTrees(); });
    connect(fitButton, &QPushButton::clicked, this, [this]() { treeCanvas_->fitToView(); });
    connect(keyInput_, &QLineEdit::returnPressed, this, [this]() { insertKey(); });
}

AbstractTree& MainWindow::activeTree()
{
    const int selectedIndex = std::max(0, treeSelector_->currentIndex());
    return *trees_[static_cast<std::size_t>(selectedIndex)];
}

void MainWindow::insertKey()
{
    bool converted = false;
    const int key = keyInput_->text().toInt(&converted);
    if (!converted || key < minimumKey || key > maximumKey)
    {
        updateVisualization(QStringLiteral("Введите целое число от -100000 до 100000."));
        keyInput_->setFocus();
        return;
    }

    if (!currentKeys_.insert(key).second)
    {
        updateVisualization(QStringLiteral("Ключ %1 уже есть в общей коллекции.").arg(key));
        keyInput_->selectAll();
        keyInput_->setFocus();
        return;
    }

    for (const std::unique_ptr<AbstractTree>& tree : trees_)
    {
        tree->insert(key);
    }
    keyInput_->clear();
    updateVisualization(QStringLiteral("Ключ %1 добавлен во все представления коллекции.").arg(key));
    keyInput_->setFocus();
}

void MainWindow::eraseKey()
{
    bool converted = false;
    const int key = keyInput_->text().toInt(&converted);
    if (!converted || key < minimumKey || key > maximumKey)
    {
        updateVisualization(QStringLiteral("Введите ключ от -100000 до 100000, который нужно удалить."));
        keyInput_->setFocus();
        return;
    }

    if (currentKeys_.erase(key) == 0)
    {
        updateVisualization(QStringLiteral("Ключ %1 не найден в общей коллекции.").arg(key));
        keyInput_->selectAll();
        keyInput_->setFocus();
        return;
    }

    for (const std::unique_ptr<AbstractTree>& tree : trees_)
    {
        tree->erase(key);
    }
    keyInput_->clear();
    updateVisualization(QStringLiteral("Ключ %1 удалён из общей коллекции.").arg(key));
    keyInput_->setFocus();
}

void MainWindow::eraseKeyFromCanvas(int key)
{
    if (currentKeys_.erase(key) == 0)
    {
        return;
    }

    for (const std::unique_ptr<AbstractTree>& tree : trees_)
    {
        tree->erase(key);
    }

    updateVisualization(QStringLiteral("Ключ %1 удалён щелчком по вершине во всех деревьях.").arg(key));
}

void MainWindow::insertRandomKeys()
{
    const int requestedCount = randomCountInput_->value();
    const int availableCount = maximumKeyCount - static_cast<int>(currentKeys_.size());
    const int targetCount = std::min(requestedCount, availableCount);

    if (targetCount <= 0)
    {
        updateVisualization(QStringLiteral("Все ключи диапазона от -100000 до 100000 уже заняты."));
        return;
    }

    std::uniform_int_distribution<int> keyDistribution(minimumKey, maximumKey);
    int insertedCount = 0;

    while (insertedCount < targetCount)
    {
        const int key = keyDistribution(randomGenerator_);
        if (currentKeys_.insert(key).second)
        {
            for (const std::unique_ptr<AbstractTree>& tree : trees_)
            {
                tree->insert(key);
            }
            ++insertedCount;
        }
    }

    updateVisualization(QStringLiteral("Добавлено случайных ключей: %1.").arg(insertedCount));
}

void MainWindow::clearAllTrees()
{
    currentKeys_.clear();
    for (const std::unique_ptr<AbstractTree>& tree : trees_)
    {
        tree->clear();
    }
    updateVisualization(QStringLiteral("Общая коллекция очищена."));
}

void MainWindow::updateVisualization(const QString& message)
{
    if (treeSelector_ == nullptr || treeCanvas_ == nullptr)
    {
        return;
    }

    const int selectedIndex = std::max(0, treeSelector_->currentIndex());
    AbstractTree& tree = activeTree();
    treeCanvas_->setTree(tree.snapshot());

    const qulonglong keyCount = static_cast<qulonglong>(currentKeys_.size());
    const QString countText = keyCount == 1 ? QStringLiteral("ключ") :
        (keyCount >= 2 && keyCount <= 4 ? QStringLiteral("ключа") : QStringLiteral("ключей"));
    countLabel_->setText(QStringLiteral("%1 %2").arg(QString::number(keyCount), countText));

    descriptionLabel_->setText(treeDescriptions_[static_cast<std::size_t>(selectedIndex)]);
    if (!message.isEmpty())
    {
        statusLabel_->setText(message);
    }
    else
    {
        statusLabel_->setText(QStringLiteral("%1  ·  %2 элементов")
            .arg(treeNames_[static_cast<std::size_t>(selectedIndex)])
            .arg(QString::number(keyCount)));
    }
}
