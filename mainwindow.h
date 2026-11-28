#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QSqlDatabase>
#include <QMainWindow>
#include "Plant.h"
#include <QList>
#include <QDockWidget>
#include <QToolBar>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    // Конструктор
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void initDatabase(); // Инициализация БД
    QSqlDatabase m_db;   // Объект базы данных

    // Настройка интерфейса (вызывается один раз в конструкторе)
    void setupCentralWidget(); // Настройка центрального виджета (таблицы)     
    void seedData(); // Генерируем тестовые данные
    void setupComboBox(); // Настройка ComboBox
    void setupToolBar(); // Настройка меню

    void updateTable(); // Обновление данных в таблице
    Ui::MainWindow *ui;
    QList<Plant> m_plants; // Cписок растений (пока In Memory)
    int m_editingRow = -1; // -1 = добавление, >=0 = редактирование
    QString m_currentImagePath; // Временное хранение пути к новой картинке

private slots:
    // CRUD операции
    void onAddClicked(); // Нажали "Добавить" (очищает панель и показывает)
    void onEditClicked(); // Нажали "Редактировать" (заполняет панель и показывает)
    void onDeleteClicked(); // Нажали "Удалить"
    void onShowReminders(); // Нажали "Напоминания"
    // Обработчики кнопок
    void onSaveClicked(); // Нажали "Сохранить" в панели (Добавляет ИЛИ Обновляет)
    void onImageSelected(); // Нажали "Выбрать изображение"
};
#endif // MAINWINDOW_H
