#include "Header.h"
// Имя папки с плейлистами: папка создаётся рядом с исполняемым файлом
const string PLAYLISTS_FOLDER = "Playlists";
// Служебная первая строка, по которой файл плейлиста отличается от других .txt
const string PLAYLIST_HEADER = "type==Playlist";
// Необязательная вторая строка файла: значение счётчика ID на момент сохранения. Благодаря ей,
// пока счётчик не исчерпан (не дошёл до MAX_ID), выданные ранее ID не повторяются и после
// повторной загрузки, даже если их композиции удалены. Если строки нет (файл старый или написан
// вручную), счётчик вычисляется как наибольший ID из файла плюс 1
const string NEXT_ID_PREFIX = "nextId==";
// Ширины столбцов таблицы плейлиста
const int W_NUM = 3;
const int W_ID = ID_WIDTH;
const int W_TITLE = 24;
const int W_ARTIST = 17;
const int W_TIME = 8;
// Назначение:  сообщает, есть ли изменения, не сохранённые в файл.
// Возвращает:  true – плейлист изменён после последней загрузки или сохранения, в том числе
//              если все композиции удалены: пустой плейлист тоже нужно сохранить, иначе в файле
//              останется старое содержимое; false – изменений нет.
bool hasUnsavedChanges(Playlist& pl) {
    return pl.modified;
}

//  ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ВЫВОДА

// Назначение:  очищает экран и выводит заголовок экрана: текст между двумя линиями.
// Параметры:   text – текст заголовка экрана.
void printScreenHeader(const string& text) {
    system("cls");
    cout << "\n ------------------------------------------------------------\n";
    cout << text;
    cout << "\n ------------------------------------------------------------\n";
}
// Назначение:  составляет строку с путём к папке с плейлистами для заголовка экрана.
// Возвращает:  строку вида "\n     Папка с плейлистами: <путь>\n".
string playlistsFolderText() {
    return "\n     Папка с плейлистами: " + playlistsFolderPath().string() + "\n";
}
// Назначение:  выводит сообщение и ждёт нажатия клавиши.
// Параметры:   msg – текст сообщения.
void showMessage(const string& msg) {
    cout << msg << "\n";
    system("pause");
}
// Назначение:  выводит информационное сообщение (не ошибка и не успешное действие):
//              «плейлист пуст», «изменений нет» и т.п. – и ждёт нажатия клавиши.
// Параметры:   msg – текст сообщения.
void showInfo(const string& msg) {
    showMessage("\n   " + msg);
}
// Назначение:  выводит сообщение об ошибке и ждёт нажатия клавиши.
// Параметры:   msg – текст после слов «Ошибка: ».
void showError(const string& msg) {
    showMessage("\n   Ошибка: " + msg);
}
// Назначение:  сообщает о возврате в главное меню и ждёт нажатия клавиши.
void showBackToMenu() {
    showMessage("\n\tВозвращение в главное меню");
}
// Назначение:  проверяет, что плейлист не пуст; если пуст – сообщает об этом
//              информационным сообщением (это не ошибка работы программы).
// Параметры:   msg – пояснение после слов «Плейлист пуст.».
// Возвращает:  true – композиции есть; false – плейлист пуст.
bool requireTracks(Playlist& pl, const string& msg) {
    if (pl.head) return true;
    showInfo("Плейлист пуст. " + msg);
    return false;
}

//    ВВОД

// Назначение:  удаляет пробельные символы в начале и конце строки.
string trim(const string& s) {
    size_t l = s.find_first_not_of(" \t\r\n");
    size_t r = s.find_last_not_of(" \t\r\n");
    // Если непробельных символов нет, обе границы не найдутся
    if (l == string::npos) return "";
    return s.substr(l, r - l + 1);
}
// Назначение:  читает строку с клавиатуры и удаляет краевые пробелы.
// Параметры:   line – сюда записывается прочитанная строка.
// Возвращает:  true – строка прочитана; false – ввод прерван (EOF, Ctrl+Z).
bool readLine(string& line) {
    if (!getline(cin, line)) {
        cin.clear();
        cout << "\n   (ввод прерван)\n";
        return false;
    }
    line = trim(line);
    return true;
}
// Назначение:  читает номер пункта меню.
// Параметры:   max – наибольший допустимый номер (наименьший всегда 0).
// Возвращает:  номер 0..max; -1 при неверном вводе; 0 при прерванном вводе
int getMenuChoice(int max) {
    string line;
    if (!readLine(line)) return 0;
    // Ошибка ввода: пустая строка, посторонний символ или больше девяти цифр
    if (line.empty() || line.size() > 9 ||
        line.find_first_not_of("0123456789") != string::npos) return -1;
    int ch = stoi(line);
    return ch <= max ? ch : -1;
}
// Назначение:  разбирает целое число из строки, состоящей только из цифр.
// Параметры:   s        – проверяемая строка;
//              maxValue – наибольшее допустимое значение (наименьшее 1);
//              value    – сюда записывается число; при ошибке не меняется.
// Возвращает:  true – число разобрано и лежит в диапазоне 1..maxValue; false – иначе.
bool parsePositiveInt(const string& s, int maxValue, int& value) {
    // Не больше девяти цифр: такое число всегда помещается в int
    if (s.empty() || s.size() > 9 || s.find_first_not_of("0123456789") != string::npos) return false;
    int v = stoi(s);
    if (v < 1 || v > maxValue) return false;
    value = v;
    return true;
}
// Назначение:  разбирает продолжительность в секундах или в формате М:СС, Ч:ММ:СС.
// Параметры:   s – введённая строка; value – сюда записывается число секунд при успехе.
// Возвращает:  true – продолжительность допустима; false – ошибка формата или диапазона.
bool parseDuration(const string& s, int& value) {
    size_t first = s.find(':');
    if (first == string::npos) return parsePositiveInt(s, MAX_DURATION, value);

    // До первого двоеточия – минуты или часы, после него – по две цифры на поле
    if (first == 0 || first > 9 || s.find_first_not_of("0123456789:") != string::npos)
        return false;
    int total = stoi(s.substr(0, first));
    if (total > MAX_DURATION / 60) return false;
    size_t pos = first;
    while (pos != string::npos) {
        size_t next = s.find(':', pos + 1);
        if (next != string::npos && pos != first) return false;
        size_t end = next == string::npos ? s.size() : next;
        if (end - pos != 3) return false;
        int part = stoi(s.substr(pos + 1, 2));
        if (part > 59) return false;
        total = total * 60 + part;
        pos = next;
    }
    if (total < MIN_DURATION || total > MAX_DURATION) return false;
    value = total;
    return true;
}
// Назначение:  заново выводит экран после неверного ввода.
// Параметры:   header   – текст заголовка экрана; пустой – ничего не перерисовывать;
//              showList – показать под заголовком весь плейлист;
//              selected – выбранная композиция для показа под плейлистом (или nullptr).
void redrawScreen(Playlist& pl, const string& header, bool showList, Track* selected) {
    if (header.empty()) return;
    printScreenHeader(header);
    if (showList) printPlaylist(pl);
    if (selected) cout << "\n " << describeTrack(pl, selected) << "\n";
}
// Назначение:  выводит вопрос и читает номер 0..max. При неверном вводе выводит сообщение об ошибке
// Параметры:   prompt   – текст вопроса вместе с вариантами ответа;
//              max      – наибольший допустимый номер (наименьший 0);
//              header, showList, selected – какой экран перерисовать после ошибки (см. redrawScreen).
// Возвращает:  номер 0..max; 0 также при прерванном вводе.
int askChoice(Playlist& pl, const string& prompt, int max, const string& header,
    bool showList, Track* selected) {
    while (true) {
        cout << prompt;
        int choice = getMenuChoice(max);
        if (choice != -1) return choice;
        if (max == 1) showError("введите 1 или 0.");
        else          showError("введите целое число от 0 до " + to_string(max) + ".");
        redrawScreen(pl, header, showList, selected);
    }
}
// Назначение:  задаёт вопрос «Да / Нет» – частный случай askChoice с номерами 1 и 0.
// Параметры:   question – текст вопроса; header, showList, selected – как в askChoice.
// Возвращает:  true – ответ «Да»; false – ответ «Нет» или прерванный ввод.
bool askYesNo(Playlist& pl, const string& question, const string& header,
    bool showList, Track* selected) {
    return askChoice(pl, "\n" + question + "\n   1. Да\n   0. Нет\n   > ", 1, header, showList, selected) == 1;
}

//    ТЕКСТ И ФОРМАТЫ

// Назначение:  переводит латинские и русские буквы (кодировка 1251) в нижний регистр.
// Параметры:   s – исходная строка (копия, оригинал не меняется).
// Возвращает:  строку в нижнем регистре.
string toLower(string s) {
    for (char& ch : s) {
        unsigned char c = (unsigned char)ch;
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        // В кодировке 1251 заглавные А-Я (0xC0-0xDF) отличаются от строчных на 0x20
        else if (c >= 0xC0 && c <= 0xDF) c += 0x20;
        // Буква Ё стоит отдельно от остальных
        else if (c == 0xA8) c = 0xB8;
        ch = (char)c;
    }
    return s;
}
// Назначение:  вес символа при сравнении названий.
// Параметры:   c – символ в нижнем регистре, кодировка 1251.
// Возвращает:  число для сравнения; буква «ё» (0xB8) получает вес между «е» и «ж»,
//              хотя по коду стоит перед «а».
int letterKey(unsigned char c) {
    if (c == 0xB8) return 0xE5 * 2 + 1;
    return c * 2;
}
// Назначение:  сравнивает два названия без учёта регистра.
// Параметры:   a, b – сравниваемые названия.
// Возвращает:  -1 – a раньше b; 0 – равны; 1 – a позже b.
int compareTitles(const string& a, const string& b) {
    string x = toLower(a);
    string y = toLower(b);
    size_t n = x.size() < y.size() ? x.size() : y.size();
    for (size_t i = 0; i < n; i++) {
        int kx = letterKey((unsigned char)x[i]);
        int ky = letterKey((unsigned char)y[i]);
        if (kx != ky) return kx < ky ? -1 : 1;
    }
    // Все общие символы равны: раньше стоит более короткая строка
    if (x.size() == y.size()) return 0;
    return x.size() < y.size() ? -1 : 1;
}
// Назначение:  обрезает строку до ширины width, заменяя конец многоточием.
// Параметры:   s – исходная строка; width – наибольшая ширина (не меньше 4).
// Возвращает:  строку не длиннее width символов. Сами данные не меняются, только вывод.
string cutText(const string& s, int width) {
    if ((int)s.size() <= width) return s;
    return s.substr(0, width - 3) + "...";
}
// Назначение:  дополняет строку пробелами справа до ширины width.
string padText(const string& s, int width) {
    if ((int)s.size() >= width) return s;
    return s + string(width - s.size(), ' ');
}
// Назначение:  делает строку ровно width символов: длинную обрезает, короткую дополняет.
//              Так вертикальные линии таблицы всегда стоят на своих местах.
string fitText(const string& s, int width) {
    return padText(cutText(s, width), width);
}
// Назначение:  записывает число 0..99 двумя цифрами: 5 -> "05".
string twoDigits(int v) {
    return v < 10 ? "0" + to_string(v) : to_string(v);
}
// Назначение:  оформляет продолжительность композиции.
// Параметры:   seconds – число секунд.
// Возвращает:  "мм:сс", а если не меньше часа – "ч:мм:сс".
string formatDuration(int seconds) {
    int h = seconds / 3600;
    int m = (seconds % 3600) / 60;
    int s = seconds % 60;
    if (h > 0) return to_string(h) + ":" + twoDigits(m) + ":" + twoDigits(s);
    return twoDigits(m) + ":" + twoDigits(s);
}
// Назначение:  оформляет общую продолжительность плейлиста в виде "ч:мм:сс".
string formatTotal(long long seconds) {
    int m = (int)((seconds % 3600) / 60);
    int s = (int)(seconds % 60);
    return to_string(seconds / 3600) + ":" + twoDigits(m) + ":" + twoDigits(s);
}
// Назначение:  оформляет идентификатор с ведущими нулями: 5 -> "000005".
string formatId(int id) {
    string s = to_string(id);
    if ((int)s.size() >= ID_WIDTH) return s;
    return string(ID_WIDTH - s.size(), '0') + s;
}

//       ОПЕРАЦИИ НАД СПИСКОМ

// Назначение:  считает композиции.
// Возвращает:  количество композиций; 0 для пустого плейлиста.
int trackCount(Playlist& pl) {
    int count = 0;
    for (Track* cur = pl.head; cur; cur = cur->next) count++;
    return count;
}
// Назначение:  находит композицию по порядковому номеру.
// Параметры:   position – номер, считая с 1.
// Возвращает:  указатель на композицию; nullptr, если композиции с таким номером нет.
Track* getTrackByPosition(Playlist& pl, int position) {
    if (position < 1) return nullptr;
    Track* cur = pl.head;
    int curPos = 1;
    while (cur && curPos < position) {
        cur = cur->next;
        curPos++;
    }
    // Если список закончился раньше, чем нашёлся нужный номер, cur уже равен nullptr
    return cur;
}
// Назначение:  определяет номер композиции в списке.
// Параметры:   t – искомая композиция.
// Возвращает:  номер, считая с 1; 0 – такой композиции в списке нет.
int trackPosition(Playlist& pl, Track* t) {
    int position = 1;
    for (Track* cur = pl.head; cur; cur = cur->next) {
        if (cur == t) return position;
        position++;
    }
    return 0;
}
// Назначение:  считает общую продолжительность всех композиций.
// Возвращает:  сумму в секундах (long long: сумма может не поместиться в int).
long long totalDuration(Playlist& pl) {
    long long total = 0;
    for (Track* cur = pl.head; cur; cur = cur->next) total += cur->duration;
    return total;
}
// Назначение:  ищет самую длинную композицию.
// Возвращает:  указатель на неё; при равенстве – первая по порядку; nullptr для пустого списка.
Track* findLongest(Playlist& pl) {
    Track* best = pl.head;
    for (Track* cur = pl.head; cur; cur = cur->next)
        if (cur->duration > best->duration) best = cur;
    return best;
}
// Назначение:  ищет самую короткую композицию.
// Возвращает:  указатель на неё; при равенстве – первая по порядку; nullptr для пустого списка.
Track* findShortest(Playlist& pl) {
    Track* best = pl.head;
    for (Track* cur = pl.head; cur; cur = cur->next)
        if (cur->duration < best->duration) best = cur;
    return best;
}
// Назначение:  ищет наименьший идентификатор, не занятый композициями плейлиста.
// Возвращает:  свободный ID; 0 – заняты все идентификаторы от 1 до MAX_ID.
int findFreeId(Playlist& pl) {
    // used[id] == true: композиция с таким ID есть в плейлисте
    vector<bool> used(MAX_ID + 1, false);
    for (Track* cur = pl.head; cur; cur = cur->next) used[cur->id] = true;
    for (int id = 1; id <= MAX_ID; id++) {
        if (!used[id]) return id;
    }
    return 0;
}
// Назначение:  проверяет, можно ли выдать новой композиции идентификатор.
// Возвращает:  true – счётчик ещё не дошёл до MAX_ID либо среди ID есть свободный
//              (композиций меньше MAX_ID); false – все идентификаторы заняты.
bool hasFreeId(Playlist& pl) {
    return pl.nextId <= MAX_ID || trackCount(pl) < MAX_ID;
}
// Назначение:  создаёт композицию с новым идентификатором; в список она не вставляется.
//              Пока счётчик не исчерпан, ID выдаются по возрастанию и после удаления
//              композиции не повторяются. Когда счётчик дошёл до конца (например, в файле есть
//              ID 999999), берётся наименьший ID, не занятый текущими композициями: такой ID
//              мог быть выдан раньше и освобождён удалением, ведь выданные ID не запоминаются.
// Параметры:   title, artist, duration – уже проверенные данные.
// Возвращает:  новую композицию; nullptr, если свободных идентификаторов нет (см. hasFreeId).
Track* createTrack(Playlist& pl, const string& title, const string& artist, int duration) {
    int id = pl.nextId;
    if (id > MAX_ID) {
        id = findFreeId(pl);
        if (id == 0) return nullptr;
    }
    else {
        // Пока счётчик не исчерпан, выданный идентификатор не повторяется, даже если композицию удалят
        pl.nextId++;
    }
    return new Track(id, title, artist, duration);
}
// Назначение:  вставляет композицию в начало списка.
// Параметры:   t – отдельная композиция (prev и next будут перезаписаны).
void insertAtHead(Playlist& pl, Track* t) {
    t->prev = nullptr;
    t->next = pl.head;
    if (pl.head) pl.head->prev = t;
    // Вставка в пустой список: композиция одновременно первая и последняя
    else         pl.tail = t;
    pl.head = t;
}
// Назначение:  вставляет композицию в конец списка.
// Параметры:   t – отдельная композиция (prev и next будут перезаписаны).
void insertAtTail(Playlist& pl, Track* t) {
    t->next = nullptr;
    t->prev = pl.tail;
    if (pl.tail) pl.tail->next = t;
    // Вставка в пустой список: композиция одновременно первая и последняя
    else         pl.head = t;
    pl.tail = t;
}
// Назначение:  вставляет композицию сразу после композиции pos.
// Параметры:   pos – композиция, уже стоящая в списке (не nullptr);
//              t   – отдельная композиция (prev и next будут перезаписаны).
void insertAfter(Playlist& pl, Track* pos, Track* t) {
    t->prev = pos;
    t->next = pos->next;
    if (pos->next) pos->next->prev = t;
    // Вставка после последней: меняется конец списка
    else           pl.tail = t;
    pos->next = t;
}
// Назначение:  отцепляет композицию от списка и перевязывает соседей друг с другом.
//              Из памяти композиция не удаляется, её можно вставить заново.
// Параметры:   t – композиция, стоящая в списке.
void unlink(Playlist& pl, Track* t) {
    // Удаляется первая – меняется начало списка
    if (t->prev) t->prev->next = t->next;
    else         pl.head = t->next;
    // Удаляется последняя – меняется конец списка
    if (t->next) t->next->prev = t->prev;
    else         pl.tail = t->prev;
    t->prev = nullptr;
    t->next = nullptr;
}
// Назначение:  удаляет композицию из списка и освобождает её память.
// Параметры:   t – композиция, стоящая в списке.
void deleteTrack(Playlist& pl, Track* t) {
    if (!t) return;
    unlink(pl, t);
    delete t;
}
// Назначение:  переносит композицию на другую позицию.
// Параметры:   t      – переносимая композиция;
//              newPos – номер, который она получит: 1 – в начало, количество – в конец;
//                       проверен вызывающей функцией.
void moveTrack(Playlist& pl, Track* t, int newPos) {
    if (!t || newPos < 1) return;
    unlink(pl, t);
    if (newPos == 1) {
        insertAtHead(pl, t);
        return;
    }
    // После отцепления в списке на одну композицию меньше, поэтому предыдущая
    // для новой позиции имеет номер newPos - 1
    Track* before = getTrackByPosition(pl, newPos - 1);
    if (before) insertAfter(pl, before, t);
    else        insertAtTail(pl, t);
}
// Назначение:  освобождает память всего списка; плейлист становится пустым.
//              Счётчик идентификаторов и флаги не меняются.
void freePlaylist(Playlist& pl) {
    Track* cur = pl.head;
    while (cur) {
        // Адрес следующего запоминаем до удаления: после delete поле уже не прочитать
        Track* next = cur->next;
        delete cur;
        cur = next;
    }
    pl.head = nullptr;
    pl.tail = nullptr;
}
// Назначение:  последовательным поиском собирает композиции, подходящие под условие.
//              Один обход для всех способов выбора: различается только условие.
// Параметры:   mode   – BY_POSITION, BY_ID или BY_TITLE;
//              number – номер или id (для BY_TITLE не используется);
//              text   – часть названия без учёта регистра (для остальных режимов не используется);
//              result – сюда добавляются найденные композиции в порядке списка.
// Возвращает:  количество найденных композиций.
int findTracks(Playlist& pl, int mode, int number, const string& text, vector<Track*>& result) {
    string needle = toLower(text);
    int position = 1;
    for (Track* cur = pl.head; cur; cur = cur->next) {
        bool match = false;
        if (mode == BY_POSITION)   match = (position == number);
        else if (mode == BY_ID)    match = (cur->id == number);
        else if (mode == BY_TITLE) match = toLower(cur->title).find(needle) != string::npos;
        if (match) result.push_back(cur);
        position++;
    }
    return (int)result.size();
}
// Назначение:  сравнивает два названия с учётом направления сортировки.
// Параметры:   a, b       – сравниваемые названия;
//              descending – true по убыванию, false по возрастанию.
// Возвращает:  true – a должно стоять строго раньше b; для равных названий false.
bool titleBefore(const string& a, const string& b, bool descending) {
    int c = compareTitles(a, b);
    return descending ? c > 0 : c < 0;
}
// Назначение:  проверяет, упорядочен ли плейлист по названию.
// Параметры:   descending – направление: true по убыванию.
// Возвращает:  true – ни одна композиция не стоит раньше предыдущей; false – иначе.
bool isSortedByTitle(Playlist& pl, bool descending) {
    for (Track* cur = pl.head; cur && cur->next; cur = cur->next)
        if (titleBefore(cur->next->title, cur->title, descending)) return false;
    return true;
}
// Назначение:  сортирует плейлист по названию методом вставок. Узлы перекладываются
//              по ссылкам prev и next, данные не копируются, поэтому id остаётся
//              у своей композиции. Сортировка устойчивая: равные названия сохраняют порядок.
// Параметры:   descending – направление: true по убыванию, false по возрастанию.
void sortByTitle(Playlist& pl, bool descending) {
    // Необработанные композиции; отсортированная часть строится заново с пустого списка
    Track* rest = pl.head;
    pl.head = nullptr;
    pl.tail = nullptr;
    while (rest) {
        Track* node = rest;
        rest = rest->next;
        node->prev = nullptr;
        node->next = nullptr;
        // Идём от конца отсортированной части назад, пока вставляемая должна стоять раньше.
        // Равные названия не обгоняются, поэтому порядок среди них не меняется
        Track* pos = pl.tail;
        while (pos && titleBefore(node->title, pos->title, descending)) pos = pos->prev;
        // pos == nullptr: вставляемая раньше всех отсортированных – в начало
        if (!pos) insertAtHead(pl, node);
        else      insertAfter(pl, pos, node);
    }
}

//       ПАПКА И ФАЙЛЫ

// Назначение:  определяет путь к папке с плейлистами: «<папка с .exe>\Playlists».
// Возвращает:  путь к папке; если путь к .exe получить не удалось –
//              папку Playlists в текущей рабочей директории.
fs::path playlistsFolderPath() {
    char exePath[MAX_PATH];
    DWORD len = GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    // 0 – ошибка; MAX_PATH – путь к .exe не поместился в буфер и обрезан
    if (len == 0 || len == MAX_PATH)
        return fs::path(PLAYLISTS_FOLDER);
    return fs::path(exePath).parent_path() / PLAYLISTS_FOLDER;
}
// Назначение:  строит полный путь к файлу в папке с плейлистами.
// Параметры:   name – имя файла.
// Возвращает:  полный путь в виде строки.
string playlistFilePath(const string& name) {
    return (playlistsFolderPath() / name).string();
}
// Назначение:  проверяет, существует ли файл или папка. Версия с кодом ошибки
//              не завершает программу, если путь недоступен.
// Возвращает:  true – существует; false – нет или проверить не удалось.
bool pathExists(const string& path) {
    error_code ec;
    bool exists = fs::exists(path, ec);
    return !ec && exists;
}
// Назначение:  проверяет папку с плейлистами и при необходимости создаёт её.
//              Используется при запуске программы.
// Параметры:   announceExisting – true: сообщить, что папка найдена;
//              false: об уже существующей папке ничего не выводить.
// Возвращает:  true – папка есть или создана; false – папки нет и создать её не удалось.
bool checkPlaylistsFolder(bool announceExisting) {
    fs::path folder = playlistsFolderPath();
    error_code ec;
    bool exists = fs::exists(folder, ec);
    if (!ec && exists) {
        // По этому пути лежит файл, а не папка – создать папку с таким именем нельзя
        if (!fs::is_directory(folder, ec)) {
            cout << "\n   Ошибка: по пути\n   " << folder.string() << "\n"
                << "   находится файл, а не папка.\n"
                << "   Загрузка и сохранение файлов недоступны. Остальные функции работают.\n";
            return false;
        }
        if (announceExisting)
            cout << "\n   Папка для хранения плейлистов найдена:\n   " << folder.string() << "\n";
        return true;
    }
    cout << "\n   Папка для хранения плейлистов не найдена.\n"
        << "   Она будет создана рядом с исполняемым файлом программы:\n"
        << "   " << folder.string() << "\n";
    ec.clear();
    fs::create_directory(folder, ec);
    // Нет прав на запись, диск только для чтения и т.п.
    if (ec) {
        cout << "   Ошибка: Не удалось создать директорию: " << ec.message() << "\n"
            << "   Загрузка и сохранение файлов недоступны. Остальные функции работают.\n";
        return false;
    }
    cout << "   Папка успешно создана.\n";
    return true;
}
// Назначение:  проверяет папку перед загрузкой и сохранением: если её удалили
//              во время работы, создаёт заново и сообщает об этом.
// Возвращает:  true – папка есть или создана; false – создать не удалось
//              (сообщение уже выведено, пауза сделана).
bool ensurePlaylistsFolder(Playlist& pl) {
    error_code ec;
    // Папка на месте – ничего не выводим
    if (fs::is_directory(playlistsFolderPath(), ec)) {
        pl.folderOk = true;
        return true;
    }
    pl.folderOk = checkPlaylistsFolder(false);
    system("pause");
    return pl.folderOk;
}
// Назначение:  проверяет, что имя файла оканчивается на .txt (регистр не важен).
// Параметры:   name – имя файла.
// Возвращает:  true – расширение .txt; false – другое или его нет.
bool isTxtFile(const string& name) {
    return toLower(fs::path(name).extension().string()) == ".txt";
}
// Назначение:  добавляет к имени расширение .txt, если его ещё нет.
// Параметры:   name – имя файла.
// Возвращает:  имя с расширением .txt.
string withTxtExtension(const string& name) {
    return isTxtFile(name) ? name : name + ".txt";
}
// Назначение:  подбирает свободное имя вида имя_1.txt, имя_2.txt ...
//              Вызывается, когда файл с исходным именем уже существует.
// Параметры:   filename – имя файла с расширением .txt.
// Возвращает:  свободное имя файла с расширением .txt.
string getFreeFilename(const string& filename) {
    // Номер вставляется перед расширением: имя_1.txt, а не имя.txt_1
    string name_part = filename.substr(0, filename.size() - 4);
    int counter = 1;
    while (pathExists(playlistFilePath(name_part + "_" + to_string(counter) + ".txt"))) {
        counter++;
    }
    return name_part + "_" + to_string(counter) + ".txt";
}
// Назначение:  быстро считает композиции в файле: непустые строки после служебных
//              (type==Playlist и необязательной nextId==N). Данные не проверяются,
//              поэтому число приблизительное: файл с ошибками в строках всё равно
//              будет отклонён при загрузке.
// Параметры:   filepath – путь к файлу.
// Возвращает:  число композиций; -1 – файл не открылся или его первая строка не равна
//              type==Playlist (это не плейлист).
int countTracksInFile(const string& filepath) {
    ifstream file(filepath);
    if (!file.is_open()) return -1;
    string line;
    if (!getline(file, line) || trim(line) != PLAYLIST_HEADER) return -1;
    int count = 0;
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty() || line.compare(0, NEXT_ID_PREFIX.size(), NEXT_ID_PREFIX) == 0) continue;
        count++;
    }
    return count;
}
// Назначение:  составляет подпись файла для списка: имя и число композиций.
// Параметры:   file – файл из списка.
// Возвращает:  строку вида "rock.txt        (композиций: 12)" или "... (не плейлист)".
string fileLabel(const PlaylistFile& file) {
    string info = file.count < 0 ? "(не плейлист)" : "(композиций: " + to_string(file.count) + ")";
    return padText(file.name, 28) + " " + info;
}
// Назначение:  собирает список всех .txt файлов в указанной папке. Принадлежность файла
//              к плейлистам здесь не проверяется: файл без type==Playlist тоже виден
//              в списке, а при выборе loadPlaylist сообщает, что это не плейлист.
// Параметры:   folderPath – путь к папке с плейлистами.
// Возвращает:  список найденных файлов (имя и полный путь); пустой список,
//              если файлов нет или папку не удалось прочитать.
vector<PlaylistFile> listPlaylistFiles(const string& folderPath) {
    vector<PlaylistFile> files;
    error_code ec;
    fs::directory_iterator it(folderPath, ec);
    // Ошибка файловой системы: папка исчезла или нет прав на чтение
    if (ec) {
        if (!pathExists(folderPath))
            cout << "   Ошибка: Папка с плейлистами не найдена.\n";
        else
            cout << "   Ошибка: Не удалось прочитать папку с плейлистами. Проверьте права доступа.\n";
        return files;
    }
    fs::directory_iterator end;
    while (it != end) {
        fs::path entryPath = it->path();
        bool isFile = it->is_regular_file(ec);
        // Вложенные папки и прочее пропускаем; в список попадают все .txt файлы
        if (!ec && isFile && isTxtFile(entryPath.filename().string())) {
            PlaylistFile file_info;
            file_info.name = entryPath.filename().string();
            file_info.path = playlistFilePath(file_info.name);
            file_info.count = countTracksInFile(file_info.path);
            files.push_back(file_info);
        }
        ec.clear();
        it.increment(ec);
        // Ошибка при переходе к следующему элементу – обход прекращается
        if (ec) break;
    }
    return files;
}
// Назначение:  ищет файл в списке по части имени, введённой пользователем.
// Параметры:   files – список найденных файлов плейлистов.
// Возвращает:  номер выбранного файла в списке, считая с 1; 0 – отмена
//              (введено exit в любом регистре или ввод прерван).
int findFileByName(Playlist& pl, const vector<PlaylistFile>& files) {
    string filename;
    while (true) {
        printScreenHeader("\n     Введите часть имени файла для поиска среди найденных плейлистов.\n"
            + playlistsFolderText());
        cout << "\n   Введите имя файла (для отмены «exit»):\n > ";
        if (!readLine(filename) || toLower(filename) == "exit") return 0;
        if (filename.empty()) {
            showError("Введите хотя бы один символ");
            continue;
        }
        // Поиск без учёта регистра: и образец, и имена приводятся к нижнему
        string needle = toLower(filename);
        // Номера подходящих файлов в общем списке
        vector<int> indexFile;
        for (size_t i = 0; i < files.size(); ++i) {
            if (toLower(files[i].name).find(needle) != string::npos)
                indexFile.push_back((int)i);
        }
        if (indexFile.empty()) {
            showError("Файл не найден, попробуйте ещё раз");
            continue;
        }
        if (indexFile.size() == 1) {
            if (askYesNo(pl, " Найден файл «" + files[indexFile[0]].name + "». Загрузить его?"))
                return indexFile[0] + 1;
            continue;
        }
        // Подходит несколько файлов – пользователь выбирает один из них
        int file_choice;
        do {
            printScreenHeader("\n     Найдено несколько файлов, удовлетворяющих введённому имени.\n"
                "     Уточните, какой из них нужно загрузить.\n");
            cout << "\n ------------ УТОЧНЕНИЕ ФАЙЛА ------------\n";
            for (size_t i = 0; i < indexFile.size(); ++i) {
                cout << "   " << i + 1 << ". " << fileLabel(files[indexFile[i]]) << endl;
            }
            cout << "   0. Назад\n";
            cout << "   > ";
            file_choice = getMenuChoice((int)indexFile.size());

            if (file_choice == -1)
                showError("введите целое число от 0 до " + to_string(indexFile.size()) + ".");
        } while (file_choice == -1);
        if (file_choice == 0) return 0;
        return indexFile[file_choice - 1] + 1;
    }
}
// Назначение:  выводит список файлов плейлистов постранично (по 8 на странице)
//              и даёт выбрать один из них по номеру или по части имени.
// Параметры:   files – список найденных файлов плейлистов.
// Возвращает:  выбранный файл; файл с пустым именем – файлов нет или выбор отменён.
PlaylistFile chooseFile(Playlist& pl, const vector<PlaylistFile>& files) {
    if (files.empty()) {
        showInfo("Файлы не обнаружены");
        return PlaylistFile{ "", "", 0 };
    }
    // Больше 8 файлов не помещается на экран вместе с пояснениями
    const int max_files_on_console = 8;
    bool too_much_files = (files.size() > max_files_on_console);
    // Деление с округлением вверх: неполная последняя страница тоже считается
    int pages = ((int)files.size() + max_files_on_console - 1) / max_files_on_console;
    int page = 0;
    // Номер файла в полном списке; -1 – ошибка ввода, -2 – смена страницы
    int file_choice;
    do {
        printScreenHeader("\n     Выберите файл, из которого нужно загрузить плейлист.\n"
            "     ВНИМАНИЕ: Текущий плейлист будет заменён содержимым файла.\n"
            "     Несохранённые изменения будут утеряны.\n"
            + playlistsFolderText());

        cout << "\n ------------ ЗАГРУЗКА ПЛЕЙЛИСТА ------------\n";
        // Файлы текущей страницы: на последней их может быть меньше восьми
        int first = page * max_files_on_console;
        int left = (int)files.size() - first;
        int files_on_console = left < max_files_on_console ? left : max_files_on_console;
        for (int i = 0; i < files_on_console; i++) {
            cout << "   " << i + 1 << ". " << fileLabel(files[first + i]) << endl;
        }
        // Пункты навигации нужны, только если файлы не поместились на одну страницу
        if (too_much_files) {
            cout << "      --- страница " << page + 1 << " из " << pages << " ---" << endl;
            cout << "   " << max_files_on_console + 1 << ". Следующая страница" << endl;
            cout << "   " << max_files_on_console + 2 << ". Предыдущая страница" << endl;
            cout << "   " << max_files_on_console + 3 << ". Ввести имя файла вручную" << endl;
        }
        cout << "   0. Назад\n";
        cout << "   > ";
        file_choice = getMenuChoice(too_much_files ? max_files_on_console + 3 : files_on_console);
        // Страницы листаются по кругу: после последней снова идёт первая
        if (too_much_files && file_choice == max_files_on_console + 1) {
            page = (page + 1) % pages;
            file_choice = -2;
        }
        else if (too_much_files && file_choice == max_files_on_console + 2) {
            page = (page + pages - 1) % pages;
            file_choice = -2;
        }
        // Поиск по имени сразу возвращает номер в полном списке (или 0)
        else if (too_much_files && file_choice == max_files_on_console + 3) {
            file_choice = findFileByName(pl, files);
        }
        // Номер больше числа файлов на странице – такого пункта нет
        else if (file_choice > files_on_console) {
            file_choice = -1;
        }
        // Номер на странице переводится в номер в полном списке
        else if (file_choice > 0) {
            file_choice += first;
        }
        if (file_choice == -1) {
            string range = "от 0 до " + to_string(files_on_console);
            if (too_much_files && files_on_console < max_files_on_console)
                range += " или от " + to_string(max_files_on_console + 1) + " до " + to_string(max_files_on_console + 3);
            else if (too_much_files)
                range = "от 0 до " + to_string(max_files_on_console + 3);
            showError("введите целое число " + range + ".");
        }
    } while (file_choice < 0);
    if (file_choice == 0) {
        showMessage("\n\tЗагрузка отменена");
        return PlaylistFile{ "", "", 0 };
    }
    return files[file_choice - 1];
}
// Назначение:  разбирает строку файла вида id;название;исполнитель;секунды.
// Параметры:   line – строка файла без краевых пробелов;
//              id, title, artist, duration – сюда записываются поля при успехе;
//              err – при ошибке сюда записывается причина.
// Возвращает:  true – все поля верны; false – ошибка (причина в err).
bool parseTrackLine(const string& line, int& id, string& title, string& artist,
    int& duration, string& err) {
    // Поля делятся символом ';', который в данных запрещён
    vector<string> fields;
    size_t start = 0;
    while (true) {
        size_t sep = line.find(';', start);
        if (sep == string::npos) {
            fields.push_back(trim(line.substr(start)));
            break;
        }
        fields.push_back(trim(line.substr(start, sep - start)));
        start = sep + 1;
    }
    if (fields.size() != 4) {
        err = "неверное число полей (ожидается 4: ID;название;исполнитель;секунды).";
        return false;
    }
    // Проверка id: только цифры, не больше девяти (иначе не поместится в int)
    int idValue = 0;
    if (fields[0].empty() || fields[0].size() > 9 ||
        fields[0].find_first_not_of("0123456789") != string::npos) {
        err = "ID «" + fields[0] + "» - не число.";
        return false;
    }
    if (!parsePositiveInt(fields[0], MAX_ID, idValue)) {
        err = "ID «" + fields[0] + "» - вне диапазона (1-" + to_string(MAX_ID) + ").";
        return false;
    }
    if (fields[1].empty() || fields[2].empty()) {
        err = "пустое название или исполнитель.";
        return false;
    }
    if ((int)fields[1].size() > MAX_TEXT_LEN || (int)fields[2].size() > MAX_TEXT_LEN) {
        err = "слишком длинное название или исполнитель (не более " + to_string(MAX_TEXT_LEN) + " символов).";
        return false;
    }
    if (hasControlChars(fields[1]) || hasControlChars(fields[2])) {
        err = "в названии или исполнителе есть управляющие символы (например, табуляция).";
        return false;
    }
    int durationValue = 0;
    if (!parsePositiveInt(fields[3], MAX_DURATION, durationValue)) {
        err = "неверная продолжительность «" + fields[3] + "» (целое число секунд от 1 до "
            + to_string(MAX_DURATION) + ").";
        return false;
    }
    id = idValue;
    title = fields[1];
    artist = fields[2];
    duration = durationValue;
    return true;
}
// Назначение:  разбирает вторую строку файла вида nextId==N со счётчиком ID.
// Параметры:   line  – строка файла без краевых пробелов; начинается с «nextId==»;
//              value – сюда записывается счётчик;
//              err   – при ошибке сюда записывается причина.
// Возвращает:  true – значение верно: целое от 1 до MAX_ID + 1 (MAX_ID + 1 означает,
//              что счётчик дошёл до конца); false – ошибка (причина в err).
bool parseNextIdLine(const string& line, int& value, string& err) {
    string text = trim(line.substr(NEXT_ID_PREFIX.size()));
    // Не больше девяти цифр: такое число помещается в int
    if (text.empty() || text.size() > 9 || text.find_first_not_of("0123456789") != string::npos) {
        err = "значение «" + text + "» после nextId== - не число.";
        return false;
    }
    int number = stoi(text);
    if (number < 1 || number > MAX_ID + 1) {
        err = "значение nextId «" + text + "» - вне диапазона (1-" + to_string(MAX_ID + 1) + ").";
        return false;
    }
    value = number;
    return true;
}
// Назначение:  заменяет текущий плейлист новым; если текущий не пуст,
//              спрашивает подтверждение.
// Параметры:   fresh – новый плейлист, построенный отдельно от pl.
// Возвращает:  true – текущий плейлист заменён новым;
//              false – отказ: новый удалён, текущий не изменился.
bool replacePlaylist(Playlist& pl, Playlist& fresh) {
    if (pl.head && !askYesNo(pl, " Текущий плейлист будет заменён новым. Продолжить?")) {
        freePlaylist(fresh);
        return false;
    }
    // Память текущего плейлиста освобождается; новый переходит в pl целиком
    freePlaylist(pl);
    pl.head = fresh.head;
    pl.tail = fresh.tail;
    pl.nextId = fresh.nextId;
    fresh.head = nullptr;
    fresh.tail = nullptr;
    return true;
}
// Назначение:  загружает плейлист из файла, выбранного пользователем в папке
//              с плейлистами. При ошибке в файле (в том числе при ошибке чтения)
//              текущий плейлист не меняется. Файл без композиций загружается как пустой плейлист.
void loadPlaylist(Playlist& pl) {
    // Папка создаётся, если её уже нет, – так же, как при сохранении
    if (!ensurePlaylistsFolder(pl)) return;
    vector<PlaylistFile> playlistFiles = listPlaylistFiles(playlistsFolderPath().string());
    while (true) {
        PlaylistFile playlistFile = chooseFile(pl, playlistFiles);
        // Пустое имя – файлов нет или пользователь отменил выбор
        if (playlistFile.name.empty()) return;

        ifstream file(playlistFile.path);
        if (!file.is_open()) {
            showError("Не удалось открыть файл «" + playlistFile.name + "»");
            continue;
        }
        string line;
        // Первая строка – служебная. Файл могли изменить после построения списка, поэтому она
        // проверяется ещё раз: иначе первая строка данных была бы молча принята за служебную
        if (!getline(file, line) || trim(line) != PLAYLIST_HEADER) {
            string hint = "первая строка должна быть «" + PLAYLIST_HEADER + "».";
            // Три байта EF BB BF в начале – признак UTF-8 с BOM: строка выглядит верно, но не совпадает
            if (line.compare(0, 3, "\xEF\xBB\xBF") == 0)
                hint += "\n   Файл сохранён в UTF-8 с BOM, нужна кодировка ANSI (1251).";
            showError("файл «" + playlistFile.name + "» не является файлом плейлиста:\n   " + hint
                + "\n   Текущий плейлист не изменён.");
            continue;
        }
        // Новый плейлист строится отдельно: текущий остаётся целым,
        // пока файл не прочитан без ошибок и замена не подтверждена
        Playlist fresh = { nullptr, nullptr, 1, false, true };
        // used[id] == true: такой id в файле уже встречался
        vector<bool> used(MAX_ID + 1, false);
        int lineNum = 1;
        bool invalid = false;
    while (getline(file, line)) {
            lineNum++;
            line = trim(line);
            if (line.empty()) continue;
            // Вторая строка файла может хранить счётчик ID; в других местах такая строка – ошибка
            if (lineNum == 2 && line.compare(0, NEXT_ID_PREFIX.size(), NEXT_ID_PREFIX) == 0) {
                int savedNextId = 0;
                string nextErr;
                if (!parseNextIdLine(line, savedNextId, nextErr)) {
                    freePlaylist(fresh);
                    invalid = true;
                    showError("в файле «" + playlistFile.name + "», строка 2: " + nextErr
                        + "\n   Текущий плейлист не изменён.");
                    break;
                }
                fresh.nextId = savedNextId;
                continue;
            }
            int id = 0;
            int duration = 0;
            string title, artist, err;
            bool ok = true;
            // Файл в UTF-8 нельзя читать как 1251: названия превратятся в бессмысленный набор символов
            if (looksLikeUtf8(line)) {
                err = "текст похож на UTF-8, а нужна кодировка ANSI (1251).";
                ok = false;
            }
            else {
                ok = parseTrackLine(line, id, title, artist, duration, err);
            }
            if (ok && used[id]) {
                err = "ID «" + formatId(id) + "» повторяется.";
                ok = false;
            }
            if (!ok) {
                // Недочитанный плейлист не нужен; текущий не трогали
                freePlaylist(fresh);
            invalid = true;
                showError("в файле «" + playlistFile.name + "», строка " + to_string(lineNum)
                    + ": " + err + "\n   Текущий плейлист не изменён.");
                break;
            }
            used[id] = true;
            insertAtTail(fresh, new Track(id, title, artist, duration));
            // Счётчик не может быть меньше наибольшего ID из файла плюс 1: иначе выдался бы занятый ID
            if (id >= fresh.nextId) fresh.nextId = id + 1;
        }
        // Цикл мог закончиться не концом файла, а ошибкой чтения: тогда прочитана лишь часть
        // композиций, и такой плейлист принимать нельзя. При нормальном завершении поток дошёл
        // до конца файла (eof); состояние проверяется до close(), которое его сбрасывает
        bool readError = !invalid && (file.bad() || !file.eof());
        file.close();
        if (invalid) continue;
        if (readError) {
            freePlaylist(fresh);
            showError("не удалось прочитать файл «" + playlistFile.name + "» до конца (после строки "
                + to_string(lineNum) + ").\n   Текущий плейлист не изменён.");
            continue;
        }
        // Файл без композиций допустим: так хранится плейлист, из которого удалили всё
        int loaded = trackCount(fresh);
        if (!replacePlaylist(pl, fresh)) {
            showInfo("Плейлист не изменён");
            return;
        }
        // Плейлист совпадает с файлом – несохранённых изменений нет
        pl.modified = false;
        showMessage("\n\tПлейлист успешно загружен (композиций: " + to_string(loaded) + ")");
        return;
    }
}
// Назначение:  проверяет имя файла, введённое для сохранения.
// Параметры:   filename – имя файла (с расширением .txt или без него).
// Возвращает:  true – имя допустимо; false – имя пустое, содержит запрещённые
//              символы, оканчивается точкой или путь к файлу слишком длинный.
bool isValidFilename(const string& filename) {
    if (filename.empty()) return false;
    const string invalid_chars = "<>:\"|?*/\\";
    for (unsigned char c : filename) {
        if (c < 32 || invalid_chars.find(c) != string::npos) {
            return false;
        }
    }
    // Windows молча отбрасывает точку в конце имени
    if (filename.back() == '.') return false;
    // Полный путь не должен превышать предел Windows MAX_PATH (260 символов)
    if (playlistFilePath(filename).size() + 10 > MAX_PATH) return false;
    return true;
}
// Назначение:  составляет заголовок экрана сохранения: пояснения и путь к папке.
//              Используется при вводе имени файла и для повторного показа
//              вопроса о перезаписи после неверного ввода.
string saveScreenHeader() {
    return "\n     Сохранение плейлиста в файл.\n"
        "     Расширение .txt добавится автоматически.\n"
        + playlistsFolderText();
}
// Назначение:  сохраняет плейлист в файл в папке с плейлистами: первая строка –
//              type==Playlist, вторая – счётчик ID (nextId==N), затем каждая композиция
//              на отдельной строке. Пустой плейлист, из которого всё удалили, тоже сохраняется.
//              Если файл уже есть, предлагает перезаписать его или сохранить под новым именем.
// Возвращает:  true – плейлист записан в файл; false – сохранение отменено
//              пользователем или файл записать не удалось.
bool savePlaylist(Playlist& pl) {
    // Пустой плейлист сохраняется, только если он опустел после изменений (все композиции удалены):
    // иначе в файле осталось бы старое содержимое. Если же в плейлисте ничего не менялось, сохранять нечего
    if (!pl.modified && !requireTracks(pl, "Нет данных для сохранения.")) return false;
    if (!ensurePlaylistsFolder(pl)) return false;
    string filename;
    // Имя запрашивается, пока не будет введено допустимое или exit
    while (true) {
        printScreenHeader(saveScreenHeader());
        cout << "\n Введите имя файла (для отмены «exit»):\n > ";
        if (!readLine(filename) || toLower(filename) == "exit") {
            showMessage("\n\tСохранение отменено");
            return false;
        }
        if (!isValidFilename(filename)) {
            showError("Неверное имя файла. Не используйте символы: < > : \" | ? * / \\\n"
                "   и точку в конце имени. Возможно, имя слишком длинное.");
            continue;
        }
        break;
    }
    filename = withTxtExtension(filename);
    // Длина пути уже проверена в isValidFilename(), поэтому проверка существования
    // не завершит программу с ошибкой «слишком длинное имя»
    if (pathExists(playlistFilePath(filename))) {
        string alt = getFreeFilename(filename);
        // Файл без type==Playlist – не плейлист (чужой текстовый файл): его перезапись
        // требует отдельного подтверждения, чтобы случайно не стереть чужие данные
        bool foreign = (countTracksInFile(playlistFilePath(filename)) < 0);
        string warning = foreign
            ? "   Внимание: этот файл не является плейлистом, его содержимое будет потеряно.\n"
            : "";
        // Вопрос повторяется, если пользователь отказался перезаписывать чужой файл
        while (true) {
            // Прерванный ввод даёт 0 – отмену
            int choice = askChoice(pl, "\n Файл «" + filename + "» уже существует.\n" + warning +
                "   1. Перезаписать\n"
                "   2. Сохранить как «" + alt + "»\n"
                "   0. Отмена\n   > ", 2, saveScreenHeader());
            if (choice == 0) {
                showMessage("\n\tСохранение отменено");
                return false;
            }
            if (choice == 2) {
                filename = alt;
                break;
            }
            if (!foreign || askYesNo(pl, " Файл «" + filename + "» не является плейлистом.\n"
                " Его содержимое будет безвозвратно утеряно. Продолжить?", saveScreenHeader()))
                break;
        }
    }
    string filepath = playlistFilePath(filename);
    // Запись идёт во временный файл рядом с настоящим (расширение .tmp, в списке загрузки его нет).
    // Настоящий файл заменяется только после успешной записи, поэтому при любой ошибке
    // его прежнее содержимое остаётся нетронутым. Остатки прерванной записи
    // (например, при аварийном завершении) перезаписываются при следующем сохранении
    string tmpPath = filepath + ".tmp";
    ofstream fout(tmpPath);
    if (!fout.is_open()) {
        showError("Не удалось создать файл «" + filename + "»");
        return false;
    }
    // По служебной строке программа при загрузке отличает свои файлы от других .txt
    fout << PLAYLIST_HEADER << '\n';
    // Счётчик ID сохраняется, чтобы после загрузки ID удалённых композиций не выдавались повторно
    fout << NEXT_ID_PREFIX << formatId(pl.nextId) << '\n';
    // Каждая композиция – отдельная строка: id;название;исполнитель;секунды
    for (Track* cur = pl.head; cur; cur = cur->next) {
        fout << formatId(cur->id) << ';' << cur->title << ';' << cur->artist << ';'
            << cur->duration << '\n';
    }
    // Ошибка записи (например, нет места на диске) видна только после close()
    fout.close();
    // Функции filesystem с кодом ошибки не бросают исключений
    error_code ec;
    if (!fout) {
        filesystem::remove(tmpPath, ec);
        showError("не удалось записать файл «" + filename + "». Прежний файл не изменён.");
        return false;
    }
    // Замена настоящего файла готовым временным: временное имя при этом исчезает.
    // Если файл занят другой программой, замена не удастся – прежнее содержимое останется
    filesystem::rename(tmpPath, filepath, ec);
    if (ec) {
        filesystem::remove(tmpPath, ec);
        showError("не удалось заменить файл «" + filename + "» (возможно, он открыт в другой программе).\n"
            "   Прежний файл не изменён.");
        return false;
    }
    // Плейлист совпадает с файлом – несохранённых изменений нет
    pl.modified = false;
    showMessage("\n\tПлейлист сохранён в файл «" + filename + "»\n\tПолный путь: " + filepath);
    return true;
}

//      ПОКАЗ ПЛЕЙЛИСТА

// Назначение:  кратко описывает композицию: "ID | название - исполнитель, время".
//              Длинные тексты обрезаются только при выводе.
string trackSummary(Track* t) {
    return formatId(t->id) + " | " + cutText(t->title, 30) + " - " + cutText(t->artist, 30)
        + ", " + formatDuration(t->duration);
}
// Назначение:  описывает выбранную композицию вместе с её позицией в списке.
string describeTrack(Playlist& pl, Track* t) {
    return "Выбрана: номер " + to_string(trackPosition(pl, t)) + " | " + trackSummary(t);
}
// Назначение:  выводит одну строку таблицы плейлиста.
// Параметры:   t      – композиция;
//              number – номер строки (позиция композиции в списке).
void printTrackRow(Track* t, int number) {
    cout << " " << padText(to_string(number), W_NUM)
        << " | " << formatId(t->id)
        << " | " << fitText(t->title, W_TITLE)
        << " | " << fitText(t->artist, W_ARTIST)
        << " | " << formatDuration(t->duration) << "\n";
}
// Назначение:  выводит плейлист таблицей. Номер – позиция в списке: он не хранится,
//              а считается при выводе, поэтому после любой операции идёт подряд.
//              Ширина столбцов фиксирована, поэтому вертикальные линии выровнены.
// Параметры:   reverse – false: от первой композиции к последней по next;
//                        true: от последней к первой по prev, номера остаются настоящими;
//              caption – подпись над таблицей.
void printPlaylist(Playlist& pl, bool reverse, const string& caption) {
    if (!pl.head) {
        cout << "\n\tПлейлист пуст\n";
        return;
    }
    cout << "\n ================= " << caption << " =================\n\n";
    cout << " " << fitText("№", W_NUM) << " | " << fitText("ID", W_ID) << " | "
        << fitText("Название", W_TITLE) << " | " << fitText("Исполнитель", W_ARTIST)
        << " | Время\n";
    // Линия под заголовком: плюсы стоят точно под вертикальными линиями
    cout << string(W_NUM + 2, '-') << "+" << string(W_ID + 2, '-') << "+"
        << string(W_TITLE + 2, '-') << "+" << string(W_ARTIST + 2, '-') << "+"
        << string(W_TIME + 1, '-') << "\n";
    if (!reverse) {
        int number = 1;
        for (Track* cur = pl.head; cur; cur = cur->next) {
            printTrackRow(cur, number);
            number++;
        }
    }
    else {
        // Обход с конца: нумерация начинается с количества композиций и убывает
        int number = trackCount(pl);
        for (Track* cur = pl.tail; cur; cur = cur->prev) {
            printTrackRow(cur, number);
            number--;
        }
    }
    cout << "\n " << string(W_NUM + W_ID + W_TITLE + W_ARTIST + W_TIME + 12, '=') << "\n";
}
// Назначение:  показывает плейлист (пункты «Показ с начала» и «Показ с конца») с паузой.
// Параметры:   reverse – false: с начала; true: с конца.
void showPlaylist(Playlist& pl, bool reverse) {
    if (!requireTracks(pl, "Данных для отображения нет.")) return;
    printScreenHeader(reverse ? "\n     Просмотр плейлиста с конца.\n" : "\n     Просмотр плейлиста с начала.\n");
    printPlaylist(pl, reverse, reverse ? "ПЛЕЙЛИСТ (с конца)" : "ПЛЕЙЛИСТ (с начала)");
    system("pause");
}
// Назначение:  выводит статистику: количество композиций, общую продолжительность,
//              самую длинную и самую короткую композицию.
void showStatistics(Playlist& pl) {
    if (!requireTracks(pl, "Нет данных для статистики.")) return;
    Track* longest = findLongest(pl);
    Track* shortest = findShortest(pl);
    long long total = totalDuration(pl);
    printScreenHeader("\n     Статистика плейлиста.\n");
    cout << "\n ========== СТАТИСТИКА ПЛЕЙЛИСТА ==========\n";
    cout << "   Композиций:                " << trackCount(pl) << "\n";
    cout << "   Общая продолжительность:   " << formatTotal(total) << " (" << total << " с)\n";
    cout << "   Самая длинная:   «" << cutText(longest->title, 30) << "» - "
        << cutText(longest->artist, 30) << ", " << formatDuration(longest->duration) << "\n";
    cout << "   Самая короткая:  «" << cutText(shortest->title, 30) << "» - "
        << cutText(shortest->artist, 30) << ", " << formatDuration(shortest->duration) << "\n";
    cout << " ==========================================\n";
    system("pause");
}

//      ВВОД ДАННЫХ КОМПОЗИЦИИ

// Назначение:  проверяет, есть ли в тексте управляющие символы (табуляция и т.п.):
//              они ломают выравнивание таблицы.
// Параметры:   s – проверяемый текст.
// Возвращает:  true – управляющие символы есть; false – нет.
bool hasControlChars(const string& s) {
    for (unsigned char c : s) {
        if (c < 32 || c == 127) return true;
    }
    return false;
}
// Назначение:  проверяет, что текст выглядит как UTF-8: есть не-ASCII байты, и все они
//              образуют корректные последовательности. Настоящий текст в кодировке 1251
//              почти никогда так не выглядит, поэтому это признак файла в UTF-8.
// Параметры:   s – проверяемая строка.
// Возвращает:  true – похоже на UTF-8; false – нет (в том числе для чистого ASCII).
bool looksLikeUtf8(const string& s) {
    bool found = false;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x80) { i++; continue; }
        // Число байт продолжения зависит от первого байта символа
        int extra;
        if (c >= 0xC2 && c <= 0xDF) extra = 1;
        else if (c >= 0xE0 && c <= 0xEF) extra = 2;
        else if (c >= 0xF0 && c <= 0xF4) extra = 3;
        else return false;
        if (i + extra >= s.size()) return false;
        for (int k = 1; k <= extra; k++) {
            if (((unsigned char)s[i + k] & 0xC0) != 0x80) return false;
        }
        found = true;
        i += extra + 1;
    }
    return found;
}
// Назначение:  проверяет название или исполнителя.
// Параметры:   value     – проверяемый текст;
//              fieldName – название поля для сообщения («название», «исполнитель»);
//              err       – при ошибке сюда записывается причина.
// Возвращает:  true – текст верен; false – пуст, содержит ';' или управляющие символы
//              либо слишком длинный.
bool checkText(const string& value, const string& fieldName, string& err) {
    if (value.empty()) {
        err = fieldName + " не может быть пустым.";
        return false;
    }
    if (value.find(';') != string::npos) {
        err = "в тексте нельзя использовать символ «;» (он разделяет поля в файле).";
        return false;
    }
    if (hasControlChars(value)) {
        err = "в тексте нельзя использовать управляющие символы (например, табуляцию).";
        return false;
    }
    if ((int)value.size() > MAX_TEXT_LEN) {
        err = "слишком длинное значение (не более " + to_string(MAX_TEXT_LEN) + " символов).";
        return false;
    }
    return true;
}
// Назначение:  заново показывает экран ввода после ошибки: заголовок, плейлист
//              и уже введённые поля текущей композиции.
// Параметры:   header  – текст заголовка экрана;
//              entered – уже введённые строки (с переводами строк в конце).
void redrawInputScreen(Playlist& pl, const string& header, const string& entered) {
    printScreenHeader(header);
    printPlaylist(pl);
    cout << "\n" << entered;
}
// Назначение:  запрашивает название или исполнителя. При неверном вводе выводит сообщение,
//              ждёт нажатия клавиши и заново показывает экран.
// Параметры:   header, entered – как в redrawInputScreen;
//              prompt    – приглашение к вводу;
//              value     – сюда записывается введённый текст;
//              fieldName – название поля для сообщения об ошибке;
//              canCancel – true: пустая строка означает отмену (а не ошибку).
// Возвращает:  true – введён верный текст; false – отмена или прерванный ввод.
bool askTrackText(Playlist& pl, const string& header, const string& entered, const string& prompt,
    string& value, const string& fieldName, bool canCancel) {
    while (true) {
        cout << prompt;
        if (!readLine(value)) return false;
        if (value.empty() && canCancel) return false;
        string err;
        if (checkText(value, fieldName, err)) return true;
        showError(err);
        redrawInputScreen(pl, header, entered);
    }
}
// Назначение:  запрашивает продолжительность в секундах или в формате М:СС, Ч:ММ:СС.
// Параметры:   header, entered, prompt, canCancel – как в askTrackText;
//              value – сюда записывается продолжительность.
// Возвращает:  true – введено верное число; false – отмена или прерванный ввод.
bool askDuration(Playlist& pl, const string& header, const string& entered, const string& prompt,
    int& value, bool canCancel) {
    while (true) {
        cout << prompt;
        string line;
        if (!readLine(line)) return false;
        if (line.empty() && canCancel) return false;
        if (parseDuration(line, value)) return true;
        showError("введите продолжительность в секундах, М:СС или Ч:ММ:СС.\n"
            "   Допустимая продолжительность от " + to_string(MIN_DURATION)
            + " секунды до " + to_string(MAX_DURATION / 3600) + " часов.");
        redrawInputScreen(pl, header, entered);
    }
}
// Назначение:  запрашивает все поля новой композиции: название, исполнителя, продолжительность.
//              Пустое название или прерванный ввод (Ctrl+Z) отменяют ввод композиции.
// Параметры:   header, entered – как в redrawInputScreen;
//              title, artist, duration – сюда записываются введённые данные.
// Возвращает:  true – все поля введены; false – ввод завершён или отменён.
bool inputTrackFields(Playlist& pl, const string& header, const string& entered,
    string& title, string& artist, int& duration) {
    if (!askTrackText(pl, header, entered, "   Название (пустая строка - отмена): ",
        title, "название", true)) return false;
    // Уже введённые поля остаются на экране, если после ошибки он будет показан заново
    string entered2 = entered + "   Название: " + title + "\n";
    if (!askTrackText(pl, header, entered2, "   Исполнитель: ", artist, "исполнитель", false))
        return false;
    string entered3 = entered2 + "   Исполнитель: " + artist + "\n";
    return askDuration(pl, header, entered3, "   Продолжительность (секунды, М:СС или Ч:ММ:СС): ",
        duration, false);
}
// Назначение:  добавляет композиции в начало или в конец плейлиста по одной в цикле.
//              Каждая композиция вставляется в плейлист сразу после ввода всех её полей,
//              поэтому при прерванном вводе введённые ранее остаются в плейлисте.
//              В начало каждая новая встаёт перед предыдущими.
// Параметры:   where – ADD_HEAD или ADD_TAIL.
void addTracksUI(Playlist& pl, int where) {
    string header = (where == ADD_HEAD)
        ? "\n     Добавление композиций в начало плейлиста.\n"
        "     Каждая новая композиция встаёт перед предыдущими.\n"
        "     Пустое название завершает ввод. Введённые композиции\n"
        "     сразу попадают в плейлист.\n"
        : "\n     Добавление композиций в конец плейлиста.\n"
        "     Пустое название завершает ввод. Введённые композиции\n"
        "     сразу попадают в плейлист.\n";
    // Сколько композиций добавлено за это посещение пункта
    int added = 0;
    while (true) {
        if (!hasFreeId(pl)) {
            showError("не хватает свободных ID (максимум " + to_string(MAX_ID) + ").");
            break;
        }
        string entered = " Композиция " + to_string(added + 1) + ".\n";
        redrawInputScreen(pl, header, entered);
        string title, artist;
        int duration = 0;
        if (!inputTrackFields(pl, header, entered, title, artist, duration)) break;
        Track* t = createTrack(pl, title, artist, duration);
        if (where == ADD_HEAD) insertAtHead(pl, t);
        else                   insertAtTail(pl, t);
        pl.modified = true;
        added++;
    }
    if (added > 0) showMessage("\n\tДобавлено композиций: " + to_string(added));
}
// Назначение:  добавляет одну композицию после выбранной пользователем.
void addAfterUI(Playlist& pl) {
    if (!requireTracks(pl, "Сначала добавьте композицию в начало или в конец.")) return;
    if (!hasFreeId(pl)) {
        showError("не хватает свободных ID (максимум " + to_string(MAX_ID) + ").");
        return;
    }
    Track* chosen = chooseTrack(pl, "\n     Добавление композиции после выбранной.\n"
        "     Сначала выберите композицию, после которой нужна новая.\n");
    if (!chosen) {
        showBackToMenu();
        return;
    }
    string header = "\n     Добавление композиции после выбранной.\n"
        "     Пустое название отменяет добавление.\n";
    string entered = " " + describeTrack(pl, chosen) + "\n\n Новая композиция:\n";
    redrawInputScreen(pl, header, entered);
    string title, artist;
    int duration = 0;
    if (!inputTrackFields(pl, header, entered, title, artist, duration)) {
        showInfo("Композиция не добавлена");
        return;
    }
    Track* t = createTrack(pl, title, artist, duration);
    insertAfter(pl, chosen, t);
    pl.modified = true;
    showMessage("\n\tКомпозиция добавлена, номер: " + to_string(trackPosition(pl, t)));
}

//      ВЫБОР И ИЗМЕНЕНИЕ КОМПОЗИЦИИ

// Назначение:  даёт выбрать одну из нескольких найденных композиций. Если их больше восьми,
//              список выводится постранично (по 8 на странице), как список файлов.
// Параметры:   found – найденные композиции в порядке плейлиста.
// Возвращает:  выбранную композицию; nullptr – отмена.
Track* pickFromFound(const vector<Track*>& found) {
    // Столько же строк на странице, как в списке файлов
    const int per_page = 8;
    int total = (int)found.size();
    bool paged = (total > per_page);
    // Деление с округлением вверх: неполная последняя страница тоже считается
    int pages = (total + per_page - 1) / per_page;
    int page = 0;
    // Номер композиции в полном списке; -1 – ошибка ввода, -2 – смена страницы
    int choice;
    do {
        printScreenHeader("\n     Найдено несколько композиций. Уточните, какую выбрать.\n");
        cout << "\n ------------ УТОЧНЕНИЕ КОМПОЗИЦИИ ------------\n";
        // Композиции текущей страницы: на последней их может быть меньше восьми
        int first = page * per_page;
        int left = total - first;
        int on_page = left < per_page ? left : per_page;
        for (int i = 0; i < on_page; ++i) {
            cout << "   " << i + 1 << ". " << trackSummary(found[first + i]) << endl;
        }
        // Пункты навигации нужны, только если композиции не поместились на одну страницу
        if (paged) {
            cout << "      --- страница " << page + 1 << " из " << pages << " ---" << endl;
            cout << "   " << per_page + 1 << ". Следующая страница" << endl;
            cout << "   " << per_page + 2 << ". Предыдущая страница" << endl;
        }
        cout << "   0. Назад\n";
        cout << "   > ";
        int max_choice = paged ? per_page + 2 : on_page;
        choice = getMenuChoice(max_choice);
        // Страницы листаются по кругу: после последней снова идёт первая
        if (paged && choice == per_page + 1) {
            page = (page + 1) % pages;
            choice = -2;
        }
        else if (paged && choice == per_page + 2) {
            page = (page + pages - 1) % pages;
            choice = -2;
        }
        // Номер больше числа композиций на странице – такого пункта нет
        else if (choice > on_page) {
            choice = -1;
        }
        // Номер на странице переводится в номер в полном списке
        else if (choice > 0) {
            choice += first;
        }
        if (choice == -1)
            showError("введите целое число от 0 до " + to_string(max_choice) + ".");
    } while (choice < 0);
    if (choice == 0) return nullptr;
    return found[choice - 1];
}
// Назначение:  выбор композиции тремя способами: по номеру в списке, по id или по части
//              названия. Все способы используют один поиск findTracks.
// Параметры:   header – заголовок экрана выбора (над ним показывается весь плейлист).
// Возвращает:  выбранную композицию; nullptr – пользователь вернулся назад.
Track* chooseTrack(Playlist& pl, const string& header) {
    while (true) {
        redrawScreen(pl, header, true, nullptr);
        cout << "\n ------------ ВЫБОР КОМПОЗИЦИИ ------------\n";
        cout << "   1. По номеру в списке\n";
        cout << "   2. По ID\n";
        cout << "   3. По части названия\n";
        cout << "   0. Назад\n";
        cout << "   > ";
        int mode = getMenuChoice(3);
        if (mode == -1) {
            showError("введите целое число от 0 до 3.");
            continue;
        }
        if (mode == 0) return nullptr;

        int total = trackCount(pl);
        while (true) {
            if (mode == BY_POSITION)
                cout << "\n Введите номер композиции (1-" << total << ", 0 - отмена): ";
            else if (mode == BY_ID)
                cout << "\n Введите ID композиции (0 - отмена): ";
            else
                cout << "\n Введите часть названия (exit - отмена): ";
            string query;
            if (!readLine(query)) return nullptr;
            // Отмена возвращает к выбору способа поиска
            if (mode != BY_TITLE && query == "0") break;
            if (mode == BY_TITLE && toLower(query) == "exit") break;

            // Число для поиска по номеру или id
            int number = 0;
            if (mode == BY_POSITION && !parsePositiveInt(query, total, number)) {
                showError("номер должен быть целым числом от 1 до " + to_string(total) + ".");
                continue;
            }
            if (mode == BY_ID && !parsePositiveInt(query, MAX_ID, number)) {
                showError("ID должен быть целым числом от 1 до " + to_string(MAX_ID) + ".");
                continue;
            }
            if (mode == BY_TITLE && query.empty()) {
                showError("Введите хотя бы один символ");
                continue;
            }
            vector<Track*> found;
            int count = findTracks(pl, mode, number, query, found);
            if (count == 0) {
                if (mode == BY_ID) showError("Композиция с ID " + formatId(number) + " не найдена.");
                else               showError("Композиции с таким названием не найдены.");
                continue;
            }
            if (count == 1) return found[0];
            Track* picked = pickFromFound(found);
            if (picked) return picked;
        break;
        }
    }
}
// Назначение:  редактирует поля выбранной композиции: пользователь выбирает поле
//              и вводит новое значение; пустая строка оставляет значение без изменений.
// Параметры:   t      – выбранная композиция;
//              header – заголовок экрана для перерисовки.
void editTrackUI(Playlist& pl, Track* t, const string& header) {
    while (true) {
        // Экран перерисовывается на каждом шаге: виден результат прошлого изменения
        redrawScreen(pl, header, true, t);
        int field = askChoice(pl, "\n Что изменить?\n"
            "   1. Название            (сейчас: " + cutText(t->title, 30) + ")\n"
            "   2. Исполнитель         (сейчас: " + cutText(t->artist, 30) + ")\n"
            "   3. Продолжительность   (сейчас: " + formatDuration(t->duration) + ")\n"
            "   0. Готово\n   > ", 3, header, true, t);
        if (field == 0) return;
        string entered = " " + describeTrack(pl, t) + "\n";
        if (field == 1) {
            string value;
            if (askTrackText(pl, header, entered,
                "\n Новое название (пустая строка - оставить без изменений): ", value, "название", true)) {
                t->title = value;
                pl.modified = true;
            }
        }
        else if (field == 2) {
            string value;
            if (askTrackText(pl, header, entered,
                "\n Новый исполнитель (пустая строка - оставить без изменений): ", value, "исполнитель", true)) {
                t->artist = value;
                pl.modified = true;
            }
        }
        else {
            int value = 0;
            if (askDuration(pl, header, entered,
                "\n Новая продолжительность (секунды, М:СС или Ч:ММ:СС,\n"
                " пустая строка - оставить без изменений): ",
                value, true)) {
                t->duration = value;
                pl.modified = true;
            }
        }
    }
}
// Назначение:  удаляет выбранную композицию после подтверждения.
// Параметры:   t      – выбранная композиция (после удаления указатель недействителен);
//              header – заголовок экрана для перерисовки.
// Возвращает:  true – композиция удалена; false – пользователь отказался.
bool deleteTrackUI(Playlist& pl, Track* t, const string& header) {
    if (!askYesNo(pl, " Удалить композицию «" + cutText(t->title, 30) + "» - "
        + cutText(t->artist, 30) + " из плейлиста?", header, true, t)) return false;
    deleteTrack(pl, t);
    pl.modified = true;
    showMessage("\n\tКомпозиция удалена");
    return true;
}
// Назначение:  переносит выбранную композицию на другую позицию.
// Параметры:   t      – выбранная композиция;
//              header – заголовок экрана для перерисовки.
void moveTrackUI(Playlist& pl, Track* t, const string& header) {
    int count = trackCount(pl);
    if (count < 2) {
        showInfo("Перемещать нечего: в плейлисте меньше двух композиций");
        return;
    }
    int current = trackPosition(pl, t);
    // 0 или прерванный ввод – отмена перемещения
    int newPos = askChoice(pl, "\n Композиция сейчас под номером " + to_string(current) + ".\n"
        " Введите новый номер (1-" + to_string(count) + ", 0 - отмена): ",
        count, header, true, t);
    if (newPos == 0) return;
    if (newPos == current) {
        showInfo("Композиция уже стоит под номером " + to_string(current) + ". Изменений нет");
        return;
    }
    moveTrack(pl, t, newPos);
    pl.modified = true;
    showMessage("\n\tКомпозиция перемещена, новый номер: " + to_string(newPos));
}
// Назначение:  меню операций над выбранной композицией: редактирование, удаление,
//              перемещение. Повторяется, пока пользователь не введёт 0
//              или композиция не будет удалена.
// Параметры:   t – выбранная композиция.
void trackOperationsMenu(Playlist& pl, Track* t) {
    string header = "\n     Операции над выбранной композицией.\n"
        "     ВНИМАНИЕ! Удалённые данные невозможно восстановить.\n";
    // Пока false, меню выводится снова
    bool exit_menu = false;
    do {
        redrawScreen(pl, header, true, t);
        cout << "\n ------------ ОПЕРАЦИИ НАД КОМПОЗИЦИЕЙ ------------\n";
        cout << "   1. Редактировать данные\n";
        cout << "   2. Удалить\n";
        cout << "   3. Переместить на другой номер\n";
        cout << "   0. Назад\n";
        cout << "   > ";
        int choice = getMenuChoice(3);
        switch (choice) {
        case -1:
            showError("введите целое число от 0 до 3.");
            break;
        case 0:
            exit_menu = true;
            break;
        case 1:
            editTrackUI(pl, t, "\n     Редактирование композиции.\n"
                "     Выберите поле. Пустая строка оставляет значение без изменений.\n");
            break;
        case 2:
            // После удаления указатель t недействителен: из меню выходим сразу
            if (deleteTrackUI(pl, t, header)) exit_menu = true;
            break;
        case 3:
            moveTrackUI(pl, t, "\n     Перемещение композиции на другой номер.\n");
            break;
        default: break;
        }
    } while (!exit_menu);
}
// Назначение:  пункт «Изменить композицию»: пользователь выбирает композицию
//              (с отрисовкой плейлиста) и работает с ней в меню операций.
//              Повторяется, пока пользователь не вернётся назад или не удалит все композиции.
void changeTrackMenu(Playlist& pl) {
    if (!requireTracks(pl, "Сначала добавьте композицию.")) return;
    while (pl.head) {
        Track* chosen = chooseTrack(pl, "\n     Изменение композиции.\n"
            "     Выберите композицию, с которой нужно работать.\n");
        if (!chosen) {
            showBackToMenu();
            return;
        }
        trackOperationsMenu(pl, chosen);
    }
    showMessage("\n\tВсе композиции удалены. Плейлист пуст");
}

//     СОРТИРОВКА

// Назначение:  составляет заголовок экрана сортировки: правила сортировки.
string sortScreenHeader() {
    return "\n     Сортировка композиций по названию (без учёта регистра).\n"
        "     Сортируется весь плейлист. Равные названия сохраняют прежний порядок.\n"
        "     По возрастанию: А -> Я, по убыванию: Я -> А.\n"
        "\n     ВНИМАНИЕ! Прежний порядок после сортировки не восстановить."
        "\n   Перед сортировкой программа спросит подтверждение.\n";
}
// Назначение:  сортирует плейлист по названию: проверка, что он ещё не упорядочен,
//              подтверждение, сортировка и показ результата.
// Параметры:   descending – направление: true по убыванию, false по возрастанию.
void sortPlaylistUI(Playlist& pl, bool descending) {
    string direction = descending ? "по убыванию" : "по возрастанию";
    // Уже упорядоченный плейлист не сортируем и не спрашиваем подтверждения
    if (isSortedByTitle(pl, descending)) {
        showInfo("Плейлист уже упорядочен " + direction + ". Изменений нет");
        return;
    }
    // Прежний порядок после сортировки не восстановить, поэтому нужно подтверждение
    if (!askYesNo(pl, " Композиции будут отсортированы по названию " + direction + ". Продолжить?",
        sortScreenHeader(), true)) return;
    sortByTitle(pl, descending);
    pl.modified = true;
    cout << "\n\tПлейлист отсортирован\n";
    printPlaylist(pl);
    showMessage("");
}
// Назначение:  меню сортировки: выбор направления. Повторяется, пока пользователь не введёт 0.
void sortMenu(Playlist& pl) {
    if (!requireTracks(pl, "Данных для сортировки нет.")) return;
    if (trackCount(pl) < 2) {
        showInfo("Сортировать нечего: в плейлисте меньше двух композиций.");
        return;
    }
    bool exit_sort = false;
    do {
        redrawScreen(pl, sortScreenHeader(), true, nullptr);
        cout << "\n ------------ СОРТИРОВКА ПО НАЗВАНИЮ ------------\n";
        cout << "   1. По возрастанию (А -> Я)\n";
        cout << "   2. По убыванию    (Я -> А)\n";
        cout << "   0. Назад\n";
        cout << "   > ";
        int choice = getMenuChoice(2);
        if (choice == -1) {
            showError("введите целое число от 0 до 2.");
        }
        else if (choice == 0) {
            // Возврат в меню просмотра, а не в главное меню, поэтому без сообщения
            exit_sort = true;
        }
        else {
            sortPlaylistUI(pl, choice == 2);
        }
    } while (!exit_sort);
}
