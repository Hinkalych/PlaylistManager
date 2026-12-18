#include "Header.h"

// Назначение:  точка входа: настраивает кодировку консоли, проверяет папку с плейлистами
//              и выводит главное меню.
// Возвращает:  0  программа завершена.
int main()
{
	// Программа, исходные файлы и файлы плейлистов работают в кодировке 1251
	SetConsoleCP(1251);
	SetConsoleOutputCP(1251);
	// Плейлист создаётся здесь и передаётся в функции по ссылке
	Playlist pl = { nullptr, nullptr, 1, false, false };

	// Папка с плейлистами проверяется один раз при запуске
	printScreenHeader("\n     Программа для работы с плейлистом.\n"
		"     Проверка папки для хранения плейлистов.\n");
	pl.folderOk = checkPlaylistsFolder(true);
	system("pause");

	// Пока false, главное меню выводится снова
	bool program_exit = false;
	do {
		printScreenHeader("\n     Программа для работы с плейлистом.\n"
			"     Композиции хранятся в двусвязном списке.\n"
			+ playlistsFolderText());

		cout << "\n ------------ ГЛАВНОЕ МЕНЮ ------------\n";
		cout << "   1. Работа с файлом\n";
		cout << "   2. Просмотр плейлиста\n";
		cout << "   3. Добавить композицию\n";
		cout << "   4. Изменить композицию\n";
		cout << "   0. Выход\n";
		cout << "   > ";
		// Выбранный пункт главного меню
		int main_choice = getMenuChoice(4);
		switch (main_choice) {
			// Неверный ввод: после паузы меню выводится заново
		case -1:
			showError("введите целое число от 0 до 4.");
			break;
		case 0:
			// Перед выходом спрашиваем о несохранённых изменениях, чтобы они не пропали.
			// Сюда же попадает прерванный ввод (Ctrl+Z); тогда ответ – «Выйти без сохранения»
			if (hasUnsavedChanges(pl)) {
				int answer = askSaveBeforeExit();

				// Пользователь передумал выходить
				if (answer == 0) {
					showBackToMenu();
					break;
				}
				// Сохранение отменено (exit вместо имени, отмена перезаписи) или файл
				// не записан – программа не завершается, пользователь возвращается в меню
				if (answer == 1 && !savePlaylist(pl)) break;
			}
			program_exit = true;
			// Память списка освобождается перед завершением программы
			freePlaylist(pl);
			showMessage("\n\tДо свидания!");
			break;
		case 1:	fileMenu(pl);		break;
		case 2:	viewMenu(pl);		break;
		case 3:	addMenu(pl);		break;
		case 4:	changeTrackMenu(pl);	break;
		default: break;
		}
	} while (!program_exit);
	return 0;
}
// Назначение:  спрашивает перед выходом, что делать с несохранёнными изменениями.
// Возвращает:  1 – сохранить и выйти; 2 – выйти без сохранения (также при
//              прерванном вводе); 0 – вернуться в главное меню.
int askSaveBeforeExit() {
	while (true) {
		printScreenHeader("\n     Выход из программы.\n");
		cout << "\n Есть несохранённые изменения.";
		cout << "\n   1. Сохранить и выйти";
		cout << "\n   2. Выйти без сохранения";
		cout << "\n   0. Вернуться в главное меню\n   > ";

		string line;
		if (!readLine(line)) return 2;
		if (line == "0" || line == "1" || line == "2") return line[0] - '0';
		showError("введите целое число от 0 до 2.");
	}
}
// Назначение:  подменю «Работа с файлом»: загрузка плейлиста из файла и сохранение.
//              Повторяется, пока пользователь не введёт 0.
void fileMenu(Playlist& pl) {
	// Пока false, подменю выводится снова
	bool exit_menu = false;
	do {
		printScreenHeader("\n     Работа с файлом: загрузка плейлиста из файла и сохранение.\n"
			+ playlistsFolderText());
		if (!pl.folderOk)
			cout << "\n   Внимание: папка с плейлистами была недоступна при запуске.\n"
			"   Программа попробует создать её снова при загрузке или сохранении.\n";

		cout << "\n ------------ РАБОТА С ФАЙЛОМ ------------\n";
		cout << "   1. Загрузить из файла\n";
		cout << "   2. Сохранить в файл\n";
		cout << "   0. Назад\n";
		cout << "   > ";
		int choice = getMenuChoice(2);
		switch (choice) {
		case -1:
			showError("введите целое число от 0 до 2.");
			break;
		case 0:
			exit_menu = true;
			showBackToMenu();
			break;
		case 1:
			loadPlaylist(pl);
			break;
		case 2:
			savePlaylist(pl);
			break;
		default: break;
		}
	} while (!exit_menu);
}
// Назначение:  подменю «Просмотр плейлиста»: показ с начала и с конца, статистика,
//              сортировка по названию. Повторяется, пока пользователь не введёт 0.
void viewMenu(Playlist& pl) {
	// Пока false, подменю выводится снова
	bool exit_menu = false;
	do {
		printScreenHeader("\n     Просмотр плейлиста.\n"
			"     Здесь можно показать плейлист, посмотреть статистику\n"
			"     или отсортировать композиции по названию.\n");

		cout << "\n ------------ ПРОСМОТР ПЛЕЙЛИСТА ------------\n";
		cout << "   1. Показ с начала\n";
		cout << "   2. Показ с конца\n";
		cout << "   3. Статистика\n";
		cout << "   4. Сортировать по названию\n";
		cout << "   0. Назад\n";
		cout << "   > ";
		int choice = getMenuChoice(4);
		switch (choice) {
		case -1:
			showError("введите целое число от 0 до 4.");
			break;
		case 0:
			exit_menu = true;
			showBackToMenu();
			break;
		case 1:
			showPlaylist(pl, false);
			break;
		case 2:
			showPlaylist(pl, true);
			break;
		case 3:
			showStatistics(pl);
			break;
		case 4:
			sortMenu(pl);
			break;
		default: break;
		}
	} while (!exit_menu);
}
// Назначение:  подменю «Добавить композицию»: в начало, в конец или после выбранной.
//              Повторяется, пока пользователь не введёт 0.
void addMenu(Playlist& pl) {
	// Пока false, подменю выводится снова
	bool exit_menu = false;
	do {
		printScreenHeader("\n     Добавление композиции в плейлист.\n"
			"     Новой композиции автоматически присваивается идентификатор.\n");

		cout << "\n ------------ ДОБАВЛЕНИЕ КОМПОЗИЦИИ ------------\n";
		cout << "   1. В начало\n";
		cout << "   2. В конец\n";
		cout << "   3. После выбранной\n";
		cout << "   0. Назад\n";
		cout << "   > ";
		int choice = getMenuChoice(3);
		switch (choice) {
		case -1:
			showError("введите целое число от 0 до 3.");
			break;
		case 0:
			exit_menu = true;
			showBackToMenu();
			break;
		case 1:
			addTracksUI(pl, ADD_HEAD);
			break;
		case 2:
			addTracksUI(pl, ADD_TAIL);
			break;
		case 3:
			addAfterUI(pl);
			break;
		default: break;
		}
	} while (!exit_menu);
}
