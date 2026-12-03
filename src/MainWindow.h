#pragma once

#include "AbstractTree.h"

#include <QMainWindow>
#include <QString>

#include <memory>
#include <random>
#include <unordered_set>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;
class QSpinBox;
class TreeCanvas;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    std::vector<std::unique_ptr<AbstractTree>> trees_;
    std::vector<QString> treeNames_;
    std::vector<QString> treeDescriptions_;
    std::unordered_set<int> currentKeys_;

    QComboBox* treeSelector_ = nullptr;
    QLineEdit* keyInput_ = nullptr;
    QSpinBox* randomCountInput_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* countLabel_ = nullptr;
    QLabel* descriptionLabel_ = nullptr;
    TreeCanvas* treeCanvas_ = nullptr;

    std::mt19937 randomGenerator_;

    AbstractTree& activeTree();
    void createTrees();
    void createInterface();
    void insertKey();
    void eraseKey();
    void eraseKeyFromCanvas(int key);
    void insertRandomKeys();
    void clearAllTrees();
    void updateVisualization(const QString& message = QString());
};
