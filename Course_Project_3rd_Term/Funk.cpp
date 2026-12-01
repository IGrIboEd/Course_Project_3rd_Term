#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <ctime>
#include "Prot.h"


//надо бы потом мб ещё разбить это всё на файлы по отдельности


using namespace std;


namespace telecom {

    int Entity::aliveCount = 0;


    //доп функции, просто чтоб жизнь была проще -----------------------------------

    //я хочу вкусно и точка
    string inputLine() {
        string s;
        if (!getline(cin, s))
            throw inputException("Ввод данных прерван (конец потока ввода)");
        return s;
    }

    void waitEnter() {
        cout << "\nНажмите Enter для продолжения";
        inputLine();
    }

    void printLine(char symbol, int length) {
        cout << string(length, symbol) << endl;
    }

    string money(double value) {
        ostringstream ss;
        ss << fixed << setprecision(2) << value;
        return ss.str();
    }

    //нужен для того, чтобы при вводе допустим после того же логина удаляло пробелы после него, чтобы оно правильно прочитало
    string trim(const string& s) {
        string result = s;

        while (!result.empty() && result.front() == ' ')
            result.erase(0, 1);

        while (!result.empty() && result.back() == ' ')
            result.pop_back();

        return result;
    }


    string inputText(const string& prompt) {
        while (true) {
            cout << prompt;
            string s = trim(inputLine());
            if (s.empty())
                cout << "Поле не может быть пустым" << endl;
            else if (s.find(';') != string::npos)
                cout << "Символ ';' нельзя использовать" << endl;
            else if (s.size() > 25)
                cout << "Не более 25 символов" << endl;
            else
                return s;
        }
    }

    //функция для перевода в нижний регистр
    string toLower(string s) {
        for (char& c : s) {
            if ((c >= 'A' && c <= 'Z') || (c >= 'А' && c <= 'Я'))
                c = c + 32;
            else if (c == 'Ё')
                c = 'ё';
        }
        return s;
    }


    //проверка на то, есть ли в строке text подстрока key
    bool contains(const string& text, const string& key) {
        return toLower(text).find(toLower(key)) != string::npos;
    }


    bool askYesNo(const string& question) {
        return readNumber<int>(question + " (1 - да, 0 - нет):", 0, 1) == 1;
    }


    //функции для файлов -----------------------------------

    string readField(istream& in) {
        string field;

        if (!getline(in, field, ';'))
            throw myException("Недостаточно полей в записи");
        return field;

    }

    int toInt(const string& s) {
        istringstream ss(s);
        int value;
        char extra;

        if (!(ss >> value) || (ss >> extra))
            throw myException("Неверное целое число:'" + s + "'");
        return value;

    }


    double toDouble(const string& s) {
        istringstream ss(s);
        double value;
        char extra;

        if (!(ss >> value) || (ss >> extra))
            throw myException("Неверное число:'" + s + "'");
        return value;

    }


    void saveTariffs(const Database& db) {
        saveToFile(db.tariffs, file_tarrifs);
    }

    void saveClients(const Database& db) {
        saveToFile(db.clients, file_clients);
    }

    void saveAccounts(const Database& db) {
        saveToFile(db.accounts, file_users);
    }

    void loadAll(Database& db) {
        loadFromFile(db.tariffs, file_tarrifs, readTariff);
        loadFromFile(db.clients, file_clients, readClient);
        loadFromFile(db.accounts, file_users, readAccount);

        if (db.accounts.size() == 0) {
            shared_ptr<Account> admin = make_shared<Account>("admin", Account::hashPassword("admin"), 1);
            admin->setId(1);
            db.accounts.push_back(admin);

            saveAccounts(db);
        }
    }


    //функции для дат -----------------------------------

    Date::Date() : day(1), month(1), year(2000) {}
    Date::Date(int d, int m, int y) : day(d), month(m), year(y) {}

    bool Date::isValid(int day, int month, int year) {
        if (year < 1950 || year > 2100 || month < 1 || month > 12)
            return false;

        int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        int maxDay = daysInMonth[month - 1];

        if (month == 2 && leap)
            maxDay = 29;

        return day >= 1 && day <= maxDay;
    }

    string Date::toString() const {
        ostringstream ss;
        ss << setfill('0') << setw(2) << day << '.' << setw(2) << month << '.' << setw(4) << year;
        return ss.str();
    }

    bool Date::operator<(const Date& other) const {
        if (year != other.year)
            return year < other.year;
        if (month != other.month)
            return month < other.month;
        return day < other.day;
    }

    ostream& operator<<(ostream& out, const Date& date) {
        return out << date.toString();
    }

    istream& operator>>(istream& in, Date& date) {
        int d, m, y;
        char dot1, dot2;
        if (!(in >> d >> dot1 >> m >> dot2 >> y) || dot1 != '.' || dot2 != '.' || !Date::isValid(d, m, y)) {
            in.setstate(ios::failbit);
            return in;
        }
        date = Date(d, m, y);
        return in;
    }

    Date Date::today() {
        time_t now = time(nullptr);
        tm* local = localtime(&now);
        return Date(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
    }

    int Date::yearsBetween(const Date& from, const Date& to) {
        int years = to.year - from.year;
        if (to.month < from.month || (to.month == from.month && to.day < from.day))
            years--;
        return years < 0 ? 0 : years;
    }


    Date readDate(const string& prompt) {
        while (true) {
            cout << prompt << " (дд.мм.гггг):";
            istringstream ss(inputLine());
            Date date;
            char extra;
            if (!(ss >> date) || (ss >> extra))
                cout << "Неверная дата" << endl;
            else if (Date::today() < date)
                cout << "Дата не может быть в будущем" << endl;
            else
                return date;
        }
    }


    //функции для классов тарифов -----------------------------------

    void Tariff::write(ostream& out) const {
        out << setprecision(10) << getType() << ';' << id << ';' << name << ';' << fee << ';'
            << minutes << ';' << sms << ';' << gb << ';' << priceMinute << ';' << priceSms << ';' << priceGb;
    }

    void Tariff::read(istream& in) {

        id = toInt(readField(in));
        name = readField(in);

        fee = toDouble(readField(in));
        minutes = toInt(readField(in));
        sms = toInt(readField(in));
        gb = toInt(readField(in));

        priceMinute = toDouble(readField(in));
        priceSms = toDouble(readField(in));
        priceGb = toDouble(readField(in));

    }

    double PackageTariff::calculateCost(int usedMinutes, int usedSms, double usedGb) const {
        return fee + over(usedMinutes, minutes) * priceMinute + over(usedSms, sms) * priceSms + over(usedGb, gb) * priceGb;
    }


    double UnlimitedTariff::calculateCost(int usedMinutes, int usedSms, double) const {
        return fee + over(usedMinutes, minutes) * priceMinute
            + over(usedSms, sms) * priceSms;
    }

    //Создание тарифа нужного типа
    shared_ptr<Tariff> createTariff(int type) {
        if (type == 1)
            return make_shared<PackageTariff>();

        if (type == 2)
            return make_shared<UnlimitedTariff>();

        throw myException("Неизвестный тип тарифа:" + to_string(type));
    }

    shared_ptr<Tariff> readTariff(istream& in) {
        int type = toInt(readField(in));
        shared_ptr<Tariff> tariff = createTariff(type);
        tariff->read(in);
        return tariff;
    }


    //функции для клиентов -----------------------------------

    Client& Client::operator+=(double amount) {
        if (amount <= 0)
            throw myException("Сумма пополнения должна быть больше нуля");
        balance += amount;
        return *this;
    }

    bool Client::charge(double amount) {
        if (balance < amount)
            return false;
        balance -= amount;
        return true;
    }

    int Client::getDiscount() const {
        int years = Date::yearsBetween(connectDate, Date::today());
        if (years >= 5)
            return 10;
        if (years >= 2)
            return 5;
        return 0;
    }

    //проверка на то что номер правильный, т.е. должно начинаться с +375 и 9 цифр потом ещё должно быть
    bool Client::isValidPhone(const string& value) {
        if (value.size() != 13 || value.substr(0, 4) != "+375")
            return false;
        for (int i = 4; i < 13; i++)
            if (value[i] < '0' || value[i] > '9')
                return false;
        return true;
    }

    //для записи строки в поток
    void Client::write(ostream& out) const {
        out << setprecision(10) << id << ';' << fullName << ';' << phone << ';' << tariffId << ';' << balance
            << ';' << connectDate << ';' << usedMinutes << ';' << usedSms << ';' << usedGb << ';' << (blocked ? 1 : 0);
    }

    void Client::read(istream& in) {

        id = toInt(readField(in));
        fullName = readField(in);
        phone = readField(in);

        tariffId = toInt(readField(in));
        balance = toDouble(readField(in));

        istringstream dateText(readField(in));

        if (!(dateText >> connectDate))
            throw myException("Неверная дата в файле");

        usedMinutes = toInt(readField(in));
        usedSms = toInt(readField(in));
        usedGb = toDouble(readField(in));
        blocked = toInt(readField(in)) == 1;

    }

    shared_ptr<Client> readClient(istream& in) {
        shared_ptr<Client> client = make_shared<Client>();
        client->read(in);
        return client;
    }


    //функции для класса аккаунта -----------------------------------

    //хэширование по типу djb2, ну не гоже же паролю просто так лежать в файле
    unsigned long long Account::hashPassword(const string& password) {
        const string data = password;
        unsigned long long hash = 6767;
        for (int round = 0; round < 1000; round++)
            for (unsigned char c : data)
                hash = ((hash << 5) + hash) ^ c;
        return hash;
    }

    bool Account::isValidLogin(const string& value) {

        if (value.size() < 3 || value.size() > 20)
            return false;

        for (char c : value) {

            bool isLetter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
            bool isDigit = c >= '0' && c <= '9';

            if (!isLetter && !isDigit && c != '_')
                return false;
        }

        return true;

    }

    bool Account::isValidPassword(const string& value) {
        return value.size() >= 4 && value.size() <= 30 && value.find(';') == string::npos;
    }



    void Account::write(ostream& out) const {
        out << id << ';' << login << ';' << hash << ';' << role;
    }

    void Account::read(istream& in) {
        id = toInt(readField(in));
        login = readField(in);
        istringstream hashText(readField(in));
        if (!(hashText >> hash))
            throw myException("Неверный хеш пароля в файле");
        role = toInt(readField(in));
    }

    shared_ptr<Account> readAccount(istream& in) {
        shared_ptr<Account> account = make_shared<Account>();
        account->read(in);
        return account;
    }


    //функции для работы с аккаунтами -----------------------------------


    //регистрация
    shared_ptr<Account> loginUser(Database& db) {
        system("cls");
        cout << "---- Вход в систему ----" << endl;
        for (int attempt = 1; attempt <= 5; attempt++) {
            cout << "Логин (0 - назад):";
            string login = trim(inputLine());
            if (login == "0")
                return nullptr;
            cout << "Пароль:";
            string password = inputLine();
            for (const auto& account : db.accounts)
                if (account->getLogin() == login && account->getHash() == Account::hashPassword(password))
                    return account;
            cout << "Неверный логин или пароль (попытка " << attempt << " из 5)" << endl;
        }
        cout << "Превышено число попыток входа" << endl;
        waitEnter();
        return nullptr;
    }


    //создание аккаунта
    shared_ptr<Account> createAccount(Database& db, int role) {
        cout << "Логин (3-20 символов, 0 - отмена):";
        string login = trim(inputLine());

        if (login == "0")
            return nullptr;

        if (!Account::isValidLogin(login))
            throw myException("Логин должен содержать 3-20 символов");

        for (const auto& account : db.accounts)
            if (account->getLogin() == login)
                throw myException("Пользователь с таким логином уже существует");

        cout << "Пароль (не менее 4 символов):";
        string password = inputLine();

        if (!Account::isValidPassword(password))
            throw myException("Пароль должен содержать от 4 до 30 символов без символа ';'");

        cout << "Повторите пароль:";

        if (inputLine() != password)
            throw myException("Пароли не совпадают");

        shared_ptr<Account> account = make_shared<Account>(login, Account::hashPassword(password), role);

        account->setId(nextId(db.accounts));
        db.accounts.push_back(account);

        saveAccounts(db);

        return account;

    }


    void registerUser(Database& db) {
        system("cls");
        cout << "---- Регистрация ----" << endl;

        if (createAccount(db, 2) == nullptr)
            cout << "\nРегистрация отменена" << endl;
        else
            cout << "\nУспешная регистрация" << endl;
    }


    //функции для работы с тарифами -----------------------------------

    void printTariffs(const vector<shared_ptr<Tariff>>& list) {
        system("cls");
        if (list.empty()) {
            cout << "Тарифы не найдены" << endl;
            return;
        }

        printLine('-', 115);
        cout << left << setw(5) << "ID" << setw(27) << "Название" << setw(13) << "Тип"
            << setw(11) << "Плата" << setw(8) << "Минут" << setw(7) << "SMS"
            << setw(12) << "Интернет" << "Превышение лимита (мин/SMS/ГБ)" << endl;
        printLine('-', 115);

        for (const auto& t : list) {

            string prices = money(t->getPriceMinute()) + " / " + money(t->getPriceSms()) + " / ";

            if (t->getType() == 1)
                prices += money(t->getPriceGb());
            else
                prices += "-";

            cout << left << setw(5) << t->getId() << setw(27) << t->getName()
                << setw(13) << (t->getType() == 1 ? "Пакетный" : "Безлимитный")
                << setw(11) << money(t->getFee()) << setw(8) << t->getMinutes()
                << setw(7) << t->getSms() << setw(12) << t->internetText() << prices << endl;
        }
    }


    void showTariffs(Database& db) {
        printTariffs(db.tariffs);
    }


    //ввод всех параметров тарифа
    void fillTariff(Database& db, Tariff& tariff) {
        system("cls");
        string name = inputText("Название тарифа:");

        for (const auto& t : db.tariffs) {
            if (toLower(t->getName()) == toLower(name) && t->getId() != tariff.getId())
                throw myException("Тариф с таким названием уже существует");
        }


        double fee = readNumber<double>("Абонентская плата в месяц (BYN):", 0.0, 250.0);
        int minutes = readNumber<int>("Минут в пакете:", 0, 700);
        int sms = readNumber<int>("SMS в пакете:", 0, 1000);

        int gb = 0;
        double priceGb = 0;


        if (tariff.getType() == 1) { //у безлимитного тарифа интернет не ограничен
            gb = readNumber<int>("Гигабайт в пакете:", 0, 150);
            priceGb = readNumber<double>("Цена гигабайта сверх пакета (BYN):", 0.0, 10.0);
        }


        double priceMinute = readNumber<double>("Цена минуты сверх пакета (BYN):", 0.0, 10.0);
        double priceSms = readNumber<double>("Цена SMS сверх пакета (BYN):", 0.0, 10.0);


        tariff.set(name, fee, minutes, sms, gb, priceMinute, priceSms, priceGb);
    }


    void addTariff(Database& db) {
        system("cls");
        int type = readNumber<int>("Тип тарифа (1 - ограниченный, 2 - безлимитный):", 1, 2);

        shared_ptr<Tariff> tariff = createTariff(type);
        tariff->setId(nextId(db.tariffs));
        fillTariff(db, *tariff);

        db.tariffs.push_back(tariff);
        saveTariffs(db);
        cout << "Тариф добавлен" << endl;
    }


    void editTariff(Database& db) {
        system("cls");
        if (db.tariffs.empty()) {
            cout << "Список тарифов пуст" << endl;
            return;
        }

        printTariffs(db.tariffs);
        int id = readNumber<int>("\nID тарифа для редактирования (0 - отмена):", 0, 1000000);
        if (id == 0)
            return;

        findById(db.tariffs, id); //если такого id нет, будет ошибка

        //тип тарифа можно сменить, поэтому создаём новый объект нужного типа с тем же id
        int type = readNumber<int>("Тип тарифа (1 - ограниченный, 2 - безлимитный):", 1, 2);
        shared_ptr<Tariff> tariff = createTariff(type);
        tariff->setId(id);
        fillTariff(db, *tariff);

        for (size_t i = 0; i < db.tariffs.size(); i++) {
            if (db.tariffs[i]->getId() == id)
                db.tariffs[i] = tariff;
        }

        saveTariffs(db);
        cout << "Тариф изменён" << endl;
    }

    void deleteTariff(Database& db) {
        system("cls");
        if (db.tariffs.empty()) {
            cout << "Список тарифов пуст" << endl;
            return;
        }

        printTariffs(db.tariffs);
        int id = readNumber<int>("\nID тарифа для удаления (0 - отмена):", 0, 1000000);
        if (id == 0)
            return;

        shared_ptr<Tariff> tariff = findById(db.tariffs, id);

        for (const auto& client : db.clients)
            if (client->getTariffId() == id)
                throw myException("Нельзя удалить тариф: на нём есть клиенты");

        if (!askYesNo("Удалить тариф " + tariff->getName() + "?"))
            return;

        removeById(db.tariffs, id);
        saveTariffs(db);
        cout << "Тариф удалён" << endl;
    }

    void searchTariffs(Database& db) {
        system("cls");
        string key = inputText("Часть названия тарифа:");

        vector<shared_ptr<Tariff>> result;
        for (const auto& t : db.tariffs)
            if (contains(t->getName(), key))
                result.push_back(t);

        printTariffs(result);
    }

    void filterTariffs(Database& db) {
        system("cls");
        int mode = readNumber<int>("Фильтр (1 - по типу, 2 - по максимальной плате):", 1, 2);

        vector<shared_ptr<Tariff>> result;
        if (mode == 1) {
            int type = readNumber<int>("Тип (1 - пакетный, 2 - безлимитный):", 1, 2);
            for (const auto& t : db.tariffs)
                if (t->getType() == type)
                    result.push_back(t);
        }
        else {
            double maxFee = readNumber<double>("Максимальная плата (BYN):", 0.0, 250.0);
            for (const auto& t : db.tariffs)
                if (t->getFee() <= maxFee)
                    result.push_back(t);
        }

        printTariffs(result);
    }


    bool tariffByName(const shared_ptr<Tariff>& a, const shared_ptr<Tariff>& b) {
        return a->getName() < b->getName();
    }


    bool tariffByFee(const shared_ptr<Tariff>& a, const shared_ptr<Tariff>& b) {
        return a->getFee() < b->getFee();
    }


    void sortTariffs(Database& db) {
        int field = readNumber<int>("Сортировать по (1 - названию, 2 - плате):", 1, 2);
        int order = readNumber<int>("Порядок (1 - по возрастанию, 2 - по убыванию):", 1, 2);

        if (field == 1)
            sort(db.tariffs.begin(), db.tariffs.end(), tariffByName);
        else
            sort(db.tariffs.begin(), db.tariffs.end(), tariffByFee);


        if (order == 2)
            reverse(db.tariffs.begin(), db.tariffs.end());

        printTariffs(db.tariffs);
    }


    //функции для работы с клиентами -----------------------------------

    string tariffName(const Database& db, int tariffId) {
        for (const auto& t : db.tariffs) {
            if (t->getId() == tariffId)
                return t->getName();
        }

        return "нет тарифа";
    }

    void printClients(const vector<shared_ptr<Client>>& list, const Database& db) {

        if (list.empty()) {
            cout << "Клиенты не найдены" << endl;
            return;
        }

        printLine('-', 110);
        cout << left << setw(5) << "ID" << setw(27) << "ФИО" << setw(15) << "Телефон"
            << setw(27) << "Тариф" << setw(11) << "Баланс" << setw(12) << "Подключён" << "Статус" << endl;
        printLine('-', 110);

        for (const auto& c : list) {
            cout << left << setw(5) << c->getId() << setw(27) << c->getFullName()
                << setw(15) << c->getPhone() << setw(27) << tariffName(db, c->getTariffId())
                << setw(11) << money(c->getBalance()) << setw(12) << c->getConnectDate().toString()
                << (c->isBlocked() ? "заблокирован" : "активен") << endl;
        }

    }

    void showClients(Database& db) {
        printClients(db.clients, db);
    }


    shared_ptr<Client> findClient(const Database& db, int id) {
        return findById(db.clients, id);
    }


    shared_ptr<Client> findClient(const Database& db, const string& phone) {
        for (const auto& c : db.clients)
            if (c->getPhone() == phone)
                return c;
        throw myException("Клиент с телефоном " + phone + " не найден");
    }

    //выбор клиента по id или ньмеру телефона
    shared_ptr<Client> chooseClient(const Database& db) {

        if (db.clients.empty()) {
            cout << "Список клиентов пуст" << endl;
            return nullptr;
        }

        printClients(db.clients, db);
        cout << "\nID или телефон клиента (0 - отмена):";
        string s = trim(inputLine());

        if (s == "0")
            return nullptr;
        if (!s.empty() && s[0] == '+')
            return findClient(db, s);
        return findClient(db, toInt(s));
    }

    //показывает тарифы и просит выбрать существующий ID
    int askTariffId(const Database& db) {
        if (db.tariffs.empty())
            throw myException("Список тарифов пуст");

        printTariffs(db.tariffs);
        int id = readNumber<int>("ID тарифа:", 1, 1000000);
        findById(db.tariffs, id);
        return id;
    }

    //нужна для ввода номера телефона и его проверки
    string askPhone(const Database& db, int exceptId) {
        string phone = inputText("Телефон (+375XXXXXXXXX):");

        if (!Client::isValidPhone(phone))
            throw myException("Телефон должен быть в формате +375XXXXXXXXX");

        for (const auto& c : db.clients)
            if (c->getPhone() == phone && c->getId() != exceptId)
                throw myException("Клиент с таким телефоном уже есть");

        return phone;
    }



    void addClient(Database& db) {

        if (db.tariffs.empty())
            throw myException("Список тарифов пуст");

        shared_ptr<Client> client = make_shared<Client>();

        client->setId(nextId(db.clients));
        client->setFullName(inputText("ФИО:"));
        client->setPhone(askPhone(db, 0));
        client->setTariffId(askTariffId(db));
        client->setConnectDate(readDate("Дата подключения"));

        db.clients.push_back(client);
        saveClients(db);

        cout << "Клиент добавлен" << endl;
    }


    void editClient(Database& db) {

        shared_ptr<Client> client = chooseClient(db);

        if (client == nullptr)
            return;

        string name = inputText("Новое ФИО:");
        string phone = askPhone(db, client->getId());
        int tariffId = askTariffId(db);
        int status = readNumber<int>("Статус (1 - активен, 0 - заблокирован):", 0, 1);


        client->setFullName(name);
        client->setPhone(phone);
        client->setTariffId(tariffId);
        client->setBlocked(status == 0);


        saveClients(db);

        cout << "Данные клиента изменены" << endl;
    }

    void deleteClient(Database& db) {
        shared_ptr<Client> client = chooseClient(db);

        if (client == nullptr)
            return;

        if (!askYesNo("Удалить клиента " + client->getFullName() + "?"))
            return;

        removeById(db.clients, client->getId());
        saveClients(db);

        cout << "Клиент удалён" << endl;
    }

    void searchClients(Database& db) {
        string key = inputText("Часть ФИО или телефона:");

        vector<shared_ptr<Client>> result;

        for (const auto& c : db.clients) {
            if (contains(c->getFullName(), key) || contains(c->getPhone(), key))
                result.push_back(c);
        }


        printClients(result, db);
    }

    void filterClients(Database& db) {
        int mode = readNumber<int>("Фильтр (1 - по тарифу, 2 - по статусу):", 1, 2);

        vector<shared_ptr<Client>> result;
        if (mode == 1) {
            int tariffId = askTariffId(db);

            for (const auto& c : db.clients) {
                if (c->getTariffId() == tariffId)
                    result.push_back(c);
            }

        }
        else {
            int status = readNumber<int>("Статус (1 - активен, 0 - заблокирован):", 0, 1);

            for (const auto& c : db.clients) {
                if (c->isBlocked() == (status == 0))
                    result.push_back(c);
            }

        }

        printClients(result, db);
    }


    bool clientByName(const shared_ptr<Client>& a, const shared_ptr<Client>& b) {
        return a->getFullName() < b->getFullName();
    }


    bool clientByBalance(const shared_ptr<Client>& a, const shared_ptr<Client>& b) {
        return a->getBalance() < b->getBalance();
    }


    bool clientByDate(const shared_ptr<Client>& a, const shared_ptr<Client>& b) {
        return a->getConnectDate() < b->getConnectDate();
    }


    void sortClients(Database& db) {
        int field = readNumber<int>("Сортировать по (1 - ФИО, 2 - балансу, 3 - дате подключения):", 1, 3);
        int order = readNumber<int>("Порядок (1 - по возрастанию, 2 - по убыванию):", 1, 2);

        if (field == 1)
            sort(db.clients.begin(), db.clients.end(), clientByName);
        else if (field == 2)
            sort(db.clients.begin(), db.clients.end(), clientByBalance);
        else
            sort(db.clients.begin(), db.clients.end(), clientByDate);

        if (order == 2)
            reverse(db.clients.begin(), db.clients.end());

        printClients(db.clients, db);
    }


    void topUpClient(Database& db) {
        shared_ptr<Client> client = chooseClient(db);
        if (client == nullptr)
            return;

        double amount = readNumber<double>("Сумма пополнения (BYN):", 0.01, 100000.0);
        *client += amount;

        saveClients(db);
        cout << "Баланс:" << money(client->getBalance()) << " BYN" << endl;
    }


    void setUsage(Database& db) {
        shared_ptr<Client> client = chooseClient(db);
        if (client == nullptr)
            return;

        int minutes = readNumber<int>("Израсходовано минут:", 0, 1000000);
        int sms = readNumber<int>("Отправлено SMS:", 0, 1000000);
        double gb = readNumber<double>("Израсходовано ГБ:", 0.0, 100000.0);

        client->setUsage(minutes, sms, gb);
        saveClients(db);
        cout << "Расход записан" << endl;
    }


    //функции для счёта и отчётов -----------------------------------

    void createBill(Database& db) {
        shared_ptr<Client> client = chooseClient(db);
        if (client == nullptr)
            return;

        if (client->isBlocked())
            throw myException("Клиент заблокирован");

        shared_ptr<Tariff> tariff = findById(db.tariffs, client->getTariffId());

        double cost = tariff->calculateCost(client->getUsedMinutes(), client->getUsedSms(), client->getUsedGb());
        int discount = client->getDiscount();
        double total = cost * (100 - discount) / 100;

        if (!client->charge(total))
            throw myException("Недостаточно средств: нужно " + money(total) + " BYN, на балансе "
                + money(client->getBalance()) + " BYN");

        saveClients(db);

        cout << "========================================\n"
            << "          СЧЁТ ЗА МЕСЯЦ\n"
            << "========================================\n"
            << "Клиент:" << client->getFullName() << "\n"
            << "Телефон:" << client->getPhone() << "\n"
            << "Тариф:" << tariff->getName() << "\n"
            << "Плата:" << money(tariff->getFee()) << " BYN\n"
            << "Расход:" << client->getUsedMinutes() << " мин, " << client->getUsedSms()
            << " SMS, " << client->getUsedGb() << " ГБ\n"
            << "Стоимость услуг:" << money(cost) << " BYN\n"
            << "Скидка:" << discount << "%\n"
            << "К оплате:" << money(total) << " BYN\n"
            << "Остаток на счёте:" << money(client->getBalance()) << " BYN\n"
            << "========================================\n";
    }

    //статы тарифа за месяц (кол-во клиентов и выручка)
    TariffStats::TariffStats(const vector<shared_ptr<Tariff>>& tariffs, const vector<shared_ptr<Client>>& clients) {
        size = tariffs.size();
        rows = new Row[size];

        for (size_t i = 0; i < size; i++) {
            rows[i].id = tariffs[i]->getId();
            rows[i].name = tariffs[i]->getName();

            for (const auto& client : clients) {
                if (client->getTariffId() != tariffs[i]->getId())
                    continue;

                double cost = tariffs[i]->calculateCost(client->getUsedMinutes(), client->getUsedSms(), client->getUsedGb());
                rows[i].clients++;
                rows[i].revenue += cost * (100 - client->getDiscount()) / 100;
            }
        }
    }

    //конструктор копирования
    TariffStats::TariffStats(const TariffStats& other) : size(other.size), rows(new Row[other.size]) {
        for (size_t i = 0; i < size; i++)
            rows[i] = other.rows[i];
    }

    TariffStats& TariffStats::operator=(const TariffStats& other) {
        if (this != &other) {
            delete[] rows;
            size = other.size;
            rows = new Row[size];
            for (size_t i = 0; i < size; i++)
                rows[i] = other.rows[i];
        }
        return *this;
    }


    void showReport(Database& db) {
        TariffStats stats(db.tariffs, db.clients);
        cout << stats;
        cout << "Объектов в памяти: " << Entity::getAliveCount() << endl;

        if (askYesNo("\nСохранить отчёт в файл?"))
            saveReport(stats); //в функцию передаётся копия
    }


    void saveReport(TariffStats stats) {
        ofstream out(file_report);
        if (!out.is_open())
            throw fileException("Не удалось открыть файл " + file_report);

        stats.print(out);
        cout << "Отчёт сохранён в файл " << file_report << endl;
    }


    //функции для работы с пользователями -----------------------------------

    void showUsers(Database& db) {
        printLine('-', 50);
        cout << left << setw(6) << "ID" << setw(24) << "Логин" << "Роль" << endl;
        printLine('-', 50);

        for (const auto& account : db.accounts)
            cout << left << setw(6) << account->getId() << setw(24) << account->getLogin() << account->getRoleName() << endl;
    }

    void addUser(Database& db) {
        system("cls");
        cout << "---- Добавление пользователя ----" << endl;

        int role = readNumber<int>("Роль (1 - администратор, 2 - пользователь):", 1, 2);

        if (createAccount(db, role) == nullptr)
            cout << "Добавление отменено" << endl;
        else
            cout << "Пользователь добавлен" << endl;
    }

    void deleteUser(Database& db) {
        showUsers(db);

        int id = readNumber<int>("\nID пользователя для удаления (0 - отмена):", 0, 1000000);

        if (id == 0)
            return;

        shared_ptr<Account> account = findById(db.accounts, id);

        if (account->getId() == db.currentUser->getId())
            throw myException("Нельзя удалить самого себя");

        //последнего админа удалять нельзя
        if (account->getRole() == 1) {
            int admins = 0;

            for (const auto& a : db.accounts) {
                if (a->getRole() == 1)
                    admins++;
            }

            if (admins == 1)
                throw myException("Нельзя удалить последнего администратора");
        }

        if (!askYesNo("Удалить пользователя " + account->getLogin() + "?"))
            return;

        removeById(db.accounts, id);
        saveAccounts(db);

        cout << "Пользователь удалён" << endl;
    }

    void changePassword(Database& db) {

        cout << "Введите текущий пароль:";
        if (Account::hashPassword(inputLine()) != db.currentUser->getHash())
            throw myException("Текущий пароль указан неверно");


        cout << "Новый пароль (не менее 4 символов):";
        string password = inputLine();


        if (!Account::isValidPassword(password))
            throw myException("Пароль должен содержать от 4 до 30 символов без символа ';'");


        cout << "Повторите новый пароль:";
        if (inputLine() != password)
            throw myException("Пароли не совпадают");


        db.currentUser->setHash(Account::hashPassword(password));
        saveAccounts(db);

        cout << "Пароль изменён" << endl;
    }


    //функции для меню -----------------------------------

    //нужна для попытки выполнения переданнго действия, но при этом не завершает программу при ошибке
    void runAction(void (*action)(Database&), Database& db) {

        try {
            action(db);
        }
        catch (const inputException&) {
            throw;
        }
        catch (const myException& e) {
            cout << "\nОшибка:" << e.what() << endl;
        }

        waitEnter();
    }

    void mainMenu(Database& db) {
        bool isAdmin = db.currentUser->getRole() == 1;

        int choice;
        do {
            system("cls");
            cout << "---- Главное меню (" << db.currentUser->getLogin() << ") ----\n"
                << "1 - Тарифы\n"
                << "2 - Клиенты\n"
                << "3 - Выставить счёт клиенту\n"
                << "4 - Отчёт по тарифам\n"
                << "5 - Сменить свой пароль\n";
            if (isAdmin)
                cout << "6 - Пользователи системы\n";
            cout << "0 - Выйти из аккаунта" << endl;
            choice = readNumber<int>("Ваш выбор:", 0, isAdmin ? 6 : 5);
            switch (choice) {
            case 1:
                tariffsMenu(db);
                break;
            case 2:
                clientsMenu(db);
                break;
            case 3:
                runAction(createBill, db);
                break;
            case 4:
                runAction(showReport, db);
                break;
            case 5:
                runAction(changePassword, db);
                break;
            case 6:
                usersMenu(db);
                break;

            }
        } while (choice != 0);

    }

    void usersMenu(Database& db) {
        int choice;
        do {
            system("cls");
            cout << "---- Пользователи ----\n"
                << "1 - Показать всех\n"
                << "2 - Добавить\n"
                << "3 - Удалить\n"
                << "0 - Назад" << endl;
            choice = readNumber<int>("Ваш выбор:", 0, 3);
            switch (choice) {
            case 1:
                runAction(showUsers, db);
                break;
            case 2:
                runAction(addUser, db);
                break;
            case 3:
                runAction(deleteUser, db);
                break;
            }
        } while (choice != 0);
    }

    void tariffsMenu(Database& db) {
        bool isAdmin = db.currentUser->getRole() == 1;
        int choice;
        do {
            system("cls");
            cout << "---- Тарифы ----\n"
                << "1 - Показать все\n"
                << "2 - Поиск по названию\n"
                << "3 - Фильтрация\n"
                << "4 - Сортировка\n";
            if (isAdmin)
                cout << "5 - Добавить\n"
                << "6 - Редактировать\n"
                << "7 - Удалить\n";
            cout << "0 - Назад" << endl;
            choice = readNumber<int>("Ваш выбор:", 0, isAdmin ? 7 : 4);
            switch (choice) {
            case 1:
                runAction(showTariffs, db);
                break;
            case 2:
                runAction(searchTariffs, db);
                break;
            case 3:
                runAction(filterTariffs, db);
                break;
            case 4:
                runAction(sortTariffs, db);
                break;
            case 5:
                runAction(addTariff, db);
                break;
            case 6:
                runAction(editTariff, db);
                break;
            case 7:
                runAction(deleteTariff, db);
                break;
            }
        } while (choice != 0);
    }

    void clientsMenu(Database& db) {
        bool isAdmin = db.currentUser->getRole() == 1;
        int choice;
        do {
            system("cls");
            cout << "---- Клиенты ----\n"
                << "1 - Показать всех\n"
                << "2 - Поиск (ФИО или телефон)\n"
                << "3 - Фильтрация\n"
                << "4 - Сортировка\n"
                << "5 - Добавить\n"
                << "6 - Редактировать\n"
                << "7 - Пополнить баланс\n"
                << "8 - Записать расход за месяц\n";
            if (isAdmin)
                cout << "9 - Удалить\n";
            cout << "0 - Назад" << endl;
            choice = readNumber<int>("Ваш выбор:", 0, isAdmin ? 9 : 8);
            switch (choice) {
            case 1:
                runAction(showClients, db);
                break;
            case 2:
                runAction(searchClients, db);
                break;
            case 3:
                runAction(filterClients, db);
                break;
            case 4:
                runAction(sortClients, db);
                break;
            case 5:
                runAction(addClient, db);
                break;
            case 6:
                runAction(editClient, db);
                break;
            case 7:
                runAction(topUpClient, db);
                break;
            case 8:
                runAction(setUsage, db);
                break;
            case 9:
                runAction(deleteClient, db);
                break;
            }
        } while (choice != 0);
    }


}