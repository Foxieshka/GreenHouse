#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "utils.h"
#include <QMessageBox>
#include <QDebug>
#include <QLabel>

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDir>
#include <QFileDialog>
#include <QFile>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->dockEditor->hide(); // Прячем панель
    setWindowTitle("Каталог растений");
    setWindowIcon(QIcon(":/images/images/logo.svg"));    
    setupCentralWidget(); // Настройка центрального виджета
    setupToolBar(); // Настраиваем меню
    setupComboBox(); // Настраиваем ComboBox-ы
    initDatabase(); // Инициализируем БД
    this->seedData(); // Загружаем тестовые данные
    updateTable(); // Обновляем таблицу
    // Подключаем кнопку сохранения
    connect(ui->saveButton, &QPushButton::clicked, this, &MainWindow::onSaveClicked);
    connect(ui->selectImageButton, &QPushButton::clicked, this, &MainWindow::onImageSelected);
}

void MainWindow::onImageSelected(){
    QString filePath = QFileDialog::getOpenFileName(this,
        "Выберите изображение", "", "Images (*.png *.jpg *.jpeg *.webp)");
    if (filePath.isEmpty()) return;
    // Создаем папку "images" рядом с программой, если её нет
    QDir imagesDir(QDir(PROJECT_PATH).filePath("images"));
    if (!imagesDir.exists()) {
        imagesDir.mkpath(".");
    }
    // Генерируем уникальное имя файла (чтобы не перезаписать чужое фото)
    QString fileName = "plant_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".jpg";
    QString destPath = imagesDir.filePath(fileName);

    // Копируем файл
    if (QFile::copy(filePath, destPath)) {
        // Сохраняем ОТНОСИТЕЛЬНЫЙ путь (только имя папки и файла)
        m_currentImagePath = "images/" + fileName;
        // Показываем превью в панели
        QPixmap pixmap(destPath);
        ui->imagePreview->setPixmap(pixmap.scaled(150, 150,
                Qt::KeepAspectRatio, Qt::SmoothTransformation));
        qDebug() << "Фото скопировано в:" << destPath;
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось скопировать файл!");
    }
}

void MainWindow::initDatabase()
{
    // Инициализация подключения (например, для SQLite)
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    // Указываем путь к файлу БД (рядом с исполняемым файлом)
    QString dbPath = QDir(PROJECT_PATH).filePath("plants.db");
    m_db.setDatabaseName(dbPath);
    // Открываем
    if (!m_db.open()) {
        qDebug() << "Ошибка открытия БД:" << m_db.lastError().text();
        QMessageBox::critical(this, "Ошибка", "Не удалось открыть базу данных!");
        return;
    }
    // Создаем таблицу, если её нет
    QSqlQuery query;
    QString createTableQuery = R"(
        CREATE TABLE IF NOT EXISTS plants (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            species TEXT NOT NULL,
            light INTEGER,
            watering INTEGER,
            image_path TEXT,
            last_watered TEXT
        )
    )";
    if (!query.exec(createTableQuery)) {
        qDebug() << "Ошибка создания таблицы:" << query.lastError().text();
    }
}

void MainWindow::setupComboBox(){
    // Настройка ComboBox для Света
    ui->lightCombo->clear(); // На всякий случай очищаем
    ui->lightCombo->addItem("Тень", static_cast<int>(LightRequirement::Low));
    ui->lightCombo->addItem("Полутень", static_cast<int>(LightRequirement::Medium));
    ui->lightCombo->addItem("Яркий свет", static_cast<int>(LightRequirement::High));
    ui->lightCombo->addItem("Прямые лучи", static_cast<int>(LightRequirement::Direct));
    // Настройка ComboBox для Полива
    ui->waterCombo->clear();
    ui->waterCombo->addItem("Редкий", static_cast<int>(WateringFrequency::Rare));
    ui->waterCombo->addItem("Умеренный", static_cast<int>(WateringFrequency::Moderate));
    ui->waterCombo->addItem("Частый", static_cast<int>(WateringFrequency::Frequent));
    ui->waterCombo->addItem("Постоянный", static_cast<int>(WateringFrequency::Constant));
}

void MainWindow::setupToolBar(){
    QToolBar *toolBar = ui->toolBar;
    // Создаем кнопки toolBar
    QPushButton* editButton = new QPushButton(this);
    editButton->setIcon(QIcon(":/images/images/edit_icon.svg"));
    editButton->setText("Редактировать");
    // Убираем рамку кнопки, чтобы она выглядела как элемент тулбара
    editButton->setFlat(true);

    QPushButton* deleteButton = new QPushButton(this);
    deleteButton->setIcon(QIcon(":/images/images/delete_icon.svg"));
    deleteButton->setText("Удалить");
    deleteButton->setFlat(true);

    QPushButton* createButton = new QPushButton(this);
    createButton->setIcon(QIcon(":/images/images/add_icon.svg"));
    createButton->setText("Добавить растение");
    createButton->setFlat(true);

    // Связываем с Action
    connect(editButton, &QPushButton::clicked, this, &MainWindow::onEditClicked);
    connect(createButton, &QPushButton::clicked, this, &MainWindow::onAddClicked    );
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);

    // Заполняем меню
    toolBar->addWidget(editButton);
    toolBar->addWidget(deleteButton);
    toolBar->addWidget(createButton);
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::setupCentralWidget(){
    // Отключаем нумерацию строк
    ui->tableWidget->verticalHeader()->setVisible(false);
    // Выделять строку целиком при клике
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    // Разрешить выбирать только одну строку за раз
    ui->tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    // Растягиваем только текстовые колонки, картинку оставляем фиксированной
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents); // ID
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);            // Вид (растягиваем)
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents); // Свет
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents); // Полив
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);              // Картинка (фиксируем)
    ui->tableWidget->setColumnWidth(4, 120); // Ширина колонки с картинкой
}

// Временная функция для обновления таблицы
void MainWindow::updateTable(){    
    // Устанавливаем количество строк
    ui->tableWidget->setRowCount(m_plants.size());    

    for(int i = 0; i < m_plants.size(); ++i){
        const Plant& plant = m_plants[i];

        // Заполняем ячейки
        ui->tableWidget->setItem(i, 0, new
            QTableWidgetItem(QString::number(plant.id())));
        ui->tableWidget->setItem(i, 1, new
            QTableWidgetItem(plant.species()));

        // Пока просто пишем "Свет" и "Полив", позже сделаем красивые строки
        ui->tableWidget->setItem(i, 2, new QTableWidgetItem(lightToString(plant.light())));
        ui->tableWidget->setItem(i, 3, new QTableWidgetItem(wateringToString(plant.watering())));

        // Вставляем изображение
        QLabel *imageLabel = new QLabel();
        QString fullPath = QDir(PROJECT_PATH).filePath(plant.imagePath());
        QPixmap pixmap(fullPath);
        imageLabel->setPixmap(pixmap.scaled(120, 120,
                Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
        // Выравниваем по центру
        imageLabel->setAlignment(Qt::AlignCenter);
        // Вставляем виджет в таблицу
        ui->tableWidget->setCellWidget(i, 4, imageLabel);
    }

}

// Тестовые данные
void MainWindow::seedData(){
    m_plants.clear(); // Очищаем текущий список в памяти
    QSqlQuery query("SELECT id, species, light, watering, image_path, last_watered FROM plants");
    while (query.next()) {
        Plant p;
        p.setId(query.value(0).toInt());
        p.setSpecies(query.value(1).toString());
        p.setLight(static_cast<LightRequirement>(query.value(2).toInt()));
        p.setWatering(static_cast<WateringFrequency>(query.value(3).toInt()));
        p.setImagePath(query.value(4).toString());
        p.setLastWateredDate(query.value(5).toDate()); // если добавишь QDate в Plant
        m_plants.append(p);
    }

    qDebug() << "Загружено растений из БД:" << m_plants.size();
}

// Добавить растение
void MainWindow::onAddClicked()
{
    m_editingRow = -1; // Сбрасываем режим редактирования
    ui->saveButton->setText("Сохранить");
    // Очищаем поля
    ui->editSpecies->clear();
    ui->lightCombo->setCurrentIndex(0);
    ui->waterCombo->setCurrentIndex(0);
    // Прячем поля картинки (если нужно) и показываем панель
    ui->dockEditor->show();
}

// Удалить растение
void MainWindow::onDeleteClicked()
{
    qDebug() << "Нажата кнопка Удалить";
    // Получаем индекс текущей выбранной строки
    int row = ui->tableWidget->currentRow();
    // Не выбрана ни одна строка
    if (row < 0 || row >= m_plants.size()){
        QMessageBox::warning(this, "Внимание",
            "Сначала выберите растение в таблице!");
        return;
    }
    // Берем имя растения
    QString plantName = m_plants[row].species();
    int plantId = m_plants[row].id(); // ID для удаления
    QSqlQuery query;
    auto reply = QMessageBox::question(
        this, "Подтверждение",
        QString("Вы точно хотите удалить %1?").arg(plantName),
        QMessageBox::Yes | QMessageBox::No);

    // Если нажали "Да"
    if (reply == QMessageBox::Yes) {
        // m_plants.removeAt(row); // Удаляем из списка
        // updateTable();          // Обновляем таблицу
        query.prepare("DELETE FROM plants WHERE id = :id");
        query.bindValue(":id", plantId);
        if (!query.exec()) {
            QMessageBox::critical(this, "Ошибка", "Не удалось удалить: " + query.lastError().text());
            return;
        }
        seedData(); // Перезагружаем из БД
        updateTable();
        //checkWateringReminders(); // Обновляем уведомления (вдруг удалили "просроченное")
    }
}

// Редактировать
void MainWindow::onEditClicked(){
    qDebug() << "Нажата кнопка Редактировать";
    // Получаем индекс текущей выбранной строки
    int row = ui->tableWidget->currentRow();
    if (row < 0 || row >= m_plants.size()) {
        QMessageBox::warning(this, "Внимание", "Выберите растение для редактирования!");
        return;
    }
    // Запоминаем индекс редактируемой строки
    m_editingRow = row;
    Plant& plant = m_plants[row];

    // Заполняем Dock панель
    ui->editSpecies->setText(plant.species());
    // Выставляем нужный индекс в ComboBox
    int lightData = static_cast<int>(plant.light());
    ui->lightCombo->setCurrentIndex(ui->lightCombo->findData(lightData));
    int waterData = static_cast<int>(plant.watering());
    ui->waterCombo->setCurrentIndex(ui->waterCombo->findData(waterData));
    // Меняем текст кнопки
    ui->saveButton->setText("Обновить");

    // Меняем preview картинки
    //ui->imagePreview.s

    // Показываем панель
    ui->dockEditor->show();
}

// Главный слот сохранения
void MainWindow::onSaveClicked(){
    QString species = ui->editSpecies->text().trimmed();
    // Проверка не пуст ли Вид растения
    if (species.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите название растения!");
        return;
    }
    int lightData = ui->lightCombo->currentData().toInt();
    int waterData = ui->waterCombo->currentData().toInt();
    QSqlQuery query;

    if(m_editingRow == -1){
        // Режим создания        
        query.prepare("INSERT INTO plants (species, light, watering, image_path) "
                      "VALUES (:species, :light, :watering, :image_path)");
        query.bindValue(":species", species);
        query.bindValue(":light", lightData);
        query.bindValue(":watering", waterData);
        query.bindValue(":image_path", m_currentImagePath);
        if (!query.exec()) {
            QMessageBox::critical(this, "Ошибка", "Не удалось добавить растение: " + query.lastError().text());
            return;
        }
        // Получаем ID только что добавленной записи (нужно для Plant в памяти)
        int newId = query.lastInsertId().toInt();
        qDebug() << "Добавлено растение с ID:" << newId;
    }else{
        // Режим редактирования
        int currentId = m_plants[m_editingRow].id();
        query.prepare("UPDATE plants SET species = :species, light = :light, watering = :watering, "
                      "image_path = :image_path WHERE id = :id");
        query.bindValue(":species", species);
        query.bindValue(":light", lightData);
        query.bindValue(":watering", waterData);
        query.bindValue(":id", currentId);
        query.bindValue(":image_path", m_currentImagePath);
        if (!query.exec()) {
            QMessageBox::critical(this, "Ошибка", "Не удалось обновить растение: " + query.lastError().text());
            return;
        }
        m_editingRow = -1; // Сбрасываем флаг
    }
    // Перезагружаем данные из БД и обновляем таблицу
    seedData();
    updateTable(); // Обновляем таблицу
    // checkWateringReminders();
    ui->dockEditor->hide();
}

// Показать уведомления
void MainWindow::onShowReminders()
{
    qDebug() << "Нажата кнопка Напоминания";
    // Пока ничего не делаем
    updateTable(); // Обновляем таблицу
}

