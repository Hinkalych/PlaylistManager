#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <windows.h>
using namespace std;
namespace fs = filesystem;

// Идентификатор выводится с ведущими нулями: 000001 ... 999999 (помещается в int)
const int ID_WIDTH = 6;
const int MAX_ID = 999999;
// Наибольшая длина названия и исполнителя
const int MAX_TEXT_LEN = 100;
// Допустимая продолжительность композиции в секундах
const int MIN_DURATION = 1;
const int MAX_DURATION = 86400;
// Режимы выбора композиции
const int BY_POSITION = 1;	// по номеру в списке
const int BY_ID = 2;		// по идентификатору
const int BY_TITLE = 3;		// по части названия
// Куда добавляется композиция
const int ADD_HEAD = 1;		// в начало
const int ADD_TAIL = 2;		// в конец

// Композиция: данные и ссылки на соседей в двусвязном списке
struct Track {
	int id;			// уникальный идентификатор (1..MAX_ID), после присвоения не меняется
	string title;		// название
	string artist;		// исполнитель
	int duration;		// продолжительность в секундах
	Track* prev;		// предыдущая композиция; nullptr – композиция первая
	Track* next;		// следующая композиция; nullptr – композиция последняя

	Track(int id, const string& title, const string& artist, int duration)
		: id(id), title(title), artist(artist), duration(duration), prev(nullptr), next(nullptr) {}
};
// Плейлист: весь список вместе со служебными данными. Создаётся в main и передаётся
// в функции по ссылке, поэтому глобальных переменных нет
struct Playlist {
	Track* head;		// первая композиция; nullptr – плейлист пуст
	Track* tail;		// последняя композиция
	int nextId;		// следующий идентификатор: выдаются по возрастанию и, пока счётчик не исчерпан, не повторяются (счётчик хранится в файле)
	bool modified;		// есть изменения, не сохранённые в файл
	bool folderOk;		// папка Playlists доступна: файлы можно загружать и сохранять
};
// Найденный файл плейлиста
struct PlaylistFile {
	string name;	// имя файла для показа пользователю
	string path;	// полный путь к файлу в папке с плейлистами
	int count;	// число композиций в файле; -1 – файл не является плейлистом
};

//		ВЫВОД И ПАУЗЫ (Logic.cpp)

// Очистка экрана и заголовка: текст между двумя линиями
void printScreenHeader(const string& text);
// Строка с путём к папке с плейлистами для заголовка экрана
string playlistsFolderText();
// Сообщение с ожиданием нажатия клавиши
void showMessage(const string& msg);
// Сообщение «Ошибка: ...» с ожиданием нажатия клавиши
void showInfo(const string& msg);
void showError(const string& msg);
// Сообщение о возврате в главное меню с ожиданием нажатия клавиши
void showBackToMenu();
// Проверка, что плейлист не пуст; если пуст – сообщение об ошибке
bool requireTracks(Playlist& pl, const string& msg);

//		ВВОД (Logic.cpp)

// Удаление краевых пробелов строки
string trim(const string& s);
// Чтение строки с удалением краевых пробелов; false при прерванном вводе
bool readLine(string& line);
// Чтение номера пункта меню 0..max; -1 при неверном вводе
int getMenuChoice(int max);
// Разбор целого числа 1..maxValue из строки из цифр; false – строка не подходит
bool parsePositiveInt(const string& s, int maxValue, int& value);
// Разбор продолжительности: секунды, М:СС или Ч:ММ:СС
bool parseDuration(const string& s, int& value);
// Перерисовка экрана после ошибки: заголовок, плейлист, выбранная композиция
void redrawScreen(Playlist& pl, const string& header, bool showList, Track* selected);
// Вопрос с номерами 0..max; при ошибке перерисовывается экран (если задан header)
int askChoice(Playlist& pl, const string& prompt, int max, const string& header = "",
	bool showList = false, Track* selected = nullptr);
// Вопрос «Да / Нет»; при прерванном вводе – «Нет»
bool askYesNo(Playlist& pl, const string& question, const string& header = "",
	bool showList = false, Track* selected = nullptr);

//		ТЕКСТ И ФОРМАТЫ (Logic.cpp)

// Латиница и кириллица (кодировка 1251) в нижний регистр
string toLower(string s);
// Вес символа при сравнении названий (буква «ё» стоит между «е» и «ж»)
int letterKey(unsigned char c);
// Сравнение названий без учёта регистра: -1, 0 или 1
int compareTitles(const string& a, const string& b);
// Обрезка строки до ширины width с многоточием
string cutText(const string& s, int width);
// Дополнение строки пробелами справа до ширины width
string padText(const string& s, int width);
// Обрезка и дополнение: строка ровно width символов
string fitText(const string& s, int width);
// Число из двух цифр: 5 -> "05"
string twoDigits(int v);
// Продолжительность композиции: мм:сс или ч:мм:сс
string formatDuration(int seconds);
// Общая продолжительность: ч:мм:сс
string formatTotal(long long seconds);
// Идентификатор с ведущими нулями: 5 -> "000005"
string formatId(int id);

//		ОПЕРАЦИИ НАД СПИСКОМ (Logic.cpp)

// Количество композиций
int trackCount(Playlist& pl);
// Композиция по номеру, считая с 1; nullptr – такой нет
Track* getTrackByPosition(Playlist& pl, int position);
// Номер композиции в списке, считая с 1; 0 – композиции нет в списке
int trackPosition(Playlist& pl, Track* t);
// Общая продолжительность в секундах
long long totalDuration(Playlist& pl);
// Самая длинная композиция (при равенстве – первая); nullptr для пустого списка
Track* findLongest(Playlist& pl);
// Самая короткая композиция (при равенстве – первая); nullptr для пустого списка
Track* findShortest(Playlist& pl);
// Наименьший ID, не занятый композициями; 0 – свободных нет
int findFreeId(Playlist& pl);
// Можно ли выдать новой композиции идентификатор
bool hasFreeId(Playlist& pl);
// Создание композиции с новым идентификатором (в список не вставляется)
Track* createTrack(Playlist& pl, const string& title, const string& artist, int duration);
// Вставка в начало списка
void insertAtHead(Playlist& pl, Track* t);
// Вставка в конец списка
void insertAtTail(Playlist& pl, Track* t);
// Вставка после композиции pos
void insertAfter(Playlist& pl, Track* pos, Track* t);
// Отцепление композиции от списка без удаления из памяти
void unlink(Playlist& pl, Track* t);
// Удаление композиции из списка и из памяти
void deleteTrack(Playlist& pl, Track* t);
// Перемещение композиции на номер newPos (1..количество)
void moveTrack(Playlist& pl, Track* t, int newPos);
// Освобождение памяти всего списка; плейлист становится пустым
void freePlaylist(Playlist& pl);
// Последовательный поиск композиций по режиму (BY_...); возвращает их количество
int findTracks(Playlist& pl, int mode, int number, const string& text, vector<Track*>& result);
// Должно ли название a стоять строго раньше b
bool titleBefore(const string& a, const string& b, bool descending);
// Упорядочен ли плейлист по названию в выбранном направлении
bool isSortedByTitle(Playlist& pl, bool descending);
// Сортировка вставками по названию: перекладываются узлы, а не данные
void sortByTitle(Playlist& pl, bool descending);
// Есть ли изменения, не сохранённые в файл
bool hasUnsavedChanges(Playlist& pl);

//		ПАПКА И ФАЙЛЫ (Logic.cpp)

// Путь к папке с плейлистами рядом с исполняемым файлом
fs::path playlistsFolderPath();
// Полный путь к файлу в папке с плейлистами
string playlistFilePath(const string& name);
// Проверка папки при запуске и её создание; announceExisting – сообщать, что папка найдена
bool checkPlaylistsFolder(bool announceExisting);
// Проверка папки перед загрузкой и сохранением (создаёт её, если удалена)
bool ensurePlaylistsFolder(Playlist& pl);
// Существует ли файл или папка
bool pathExists(const string& path);
// Имя оканчивается на .txt (регистр не важен)
bool isTxtFile(const string& name);
// Добавление расширения .txt, если его нет
string withTxtExtension(const string& name);
// Свободное имя файла: имя_1.txt, имя_2.txt ...
string getFreeFilename(const string& filename);
// Число композиций в файле плейлиста; -1 – файл не открылся или не является плейлистом
int countTracksInFile(const string& filepath);
// Подпись файла в списке: имя и число композиций
string fileLabel(const PlaylistFile& file);
// Список файлов плейлистов в папке
vector<PlaylistFile> listPlaylistFiles(const string& folderPath);
// Поиск файла по части имени; номер в списке, считая с 1, или 0 – отмена
int findFileByName(Playlist& pl, const vector<PlaylistFile>& files);
// Постраничный выбор файла из списка
PlaylistFile chooseFile(Playlist& pl, const vector<PlaylistFile>& files);
// Разбор строки файла id;название;исполнитель;секунды; при ошибке в err – причина
bool parseTrackLine(const string& line, int& id, string& title, string& artist, int& duration, string& err);
// Разбор строки nextId==N со счётчиком ID; при ошибке в err – причина
bool parseNextIdLine(const string& line, int& value, string& err);
// Замена текущего плейлиста новым с подтверждением
bool replacePlaylist(Playlist& pl, Playlist& fresh);
// Загрузка плейлиста из файла
void loadPlaylist(Playlist& pl);
// Проверка имени файла для сохранения
bool isValidFilename(const string& filename);
// Заголовок экрана сохранения
string saveScreenHeader();
// Сохранение плейлиста в файл; false – отменено или не записано
bool savePlaylist(Playlist& pl);

//		ПОКАЗ (Logic.cpp)

// Краткое описание композиции: ID | название - исполнитель, время
string trackSummary(Track* t);
// Описание выбранной композиции вместе с её номером
string describeTrack(Playlist& pl, Track* t);
// Строка таблицы
void printTrackRow(Track* t, int number);
// Таблица плейлиста; reverse – от последней композиции к первой
void printPlaylist(Playlist& pl, bool reverse = false, const string& caption = "ПЛЕЙЛИСТ");
// Показ плейлиста с паузой
void showPlaylist(Playlist& pl, bool reverse);
// Статистика плейлиста
void showStatistics(Playlist& pl);

//		ДОБАВЛЕНИЕ И ИЗМЕНЕНИЕ (Logic.cpp)

// Есть ли в тексте управляющие символы (табуляция и т.п.)
bool hasControlChars(const string& s);
// Похоже ли содержимое строки на UTF-8 (признак файла не в кодировке 1251)
bool looksLikeUtf8(const string& s);
// Проверка текста названия или исполнителя; при ошибке в err – причина
bool checkText(const string& value, const string& fieldName, string& err);
// Экран ввода: заголовок, плейлист и уже введённые поля
void redrawInputScreen(Playlist& pl, const string& header, const string& entered);
// Ввод названия или исполнителя; false – пустая строка (если canCancel) или прерванный ввод
bool askTrackText(Playlist& pl, const string& header, const string& entered, const string& prompt,
	string& value, const string& fieldName, bool canCancel);
// Ввод продолжительности в секундах или в формате М:СС, Ч:ММ:СС
bool askDuration(Playlist& pl, const string& header, const string& entered, const string& prompt,
	int& value, bool canCancel);
// Ввод всех полей новой композиции; false – ввод завершён или отменён
bool inputTrackFields(Playlist& pl, const string& header, const string& entered,
	string& title, string& artist, int& duration);
// Добавление композиций в начало или в конец по одной (цикл)
void addTracksUI(Playlist& pl, int where);
// Добавление одной композиции после выбранной
void addAfterUI(Playlist& pl);
// Выбор композиции по номеру, id или части названия; nullptr – отмена
Track* chooseTrack(Playlist& pl, const string& header);
// Выбор одной композиции из нескольких найденных (постранично); nullptr – отмена
Track* pickFromFound(const vector<Track*>& found);
// Редактирование полей выбранной композиции
void editTrackUI(Playlist& pl, Track* t, const string& header);
// Удаление выбранной композиции с подтверждением; true – удалена
bool deleteTrackUI(Playlist& pl, Track* t, const string& header);
// Перемещение выбранной композиции на другой номер
void moveTrackUI(Playlist& pl, Track* t, const string& header);
// Меню операций над выбранной композицией
void trackOperationsMenu(Playlist& pl, Track* t);
// Пункт «Изменить композицию»: выбор композиции и операции над ней
void changeTrackMenu(Playlist& pl);

//		СОРТИРОВКА (Logic.cpp)

// Заголовок экрана сортировки
string sortScreenHeader();
// Сортировка с проверкой «уже упорядочен» и подтверждением
void sortPlaylistUI(Playlist& pl, bool descending);
// Меню выбора направления сортировки
void sortMenu(Playlist& pl);

//		МЕНЮ (Main.cpp)

// Подменю «Работа с файлом»
void fileMenu(Playlist& pl);
// Подменю «Просмотр плейлиста»
void viewMenu(Playlist& pl);
// Подменю «Добавить композицию»
void addMenu(Playlist& pl);
// Вопрос перед выходом: 1 – сохранить и выйти, 2 – выйти без сохранения, 0 – в меню
int askSaveBeforeExit();
