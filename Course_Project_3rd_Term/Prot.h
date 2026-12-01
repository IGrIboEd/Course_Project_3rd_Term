#pragma once
#include "Classes.h"
#include <ctime>

namespace telecom {

    //доп функции
    std::string inputLine();
    void waitEnter();
    void printLine(char symbol, int length);
    std::string money(double value);
    std::string trim(const std::string& s);
    std::string inputText(const std::string& prompt);
    std::string toLower(std::string s);
    bool contains(const std::string& text, const std::string& key);
    bool askYesNo(const std::string& question);

    //функции для файлов
    std::string readField(std::istream& in);
    int toInt(const std::string& s);
    double toDouble(const std::string& s);
    void saveTariffs(const Database& db);
    void saveClients(const Database& db);
    void saveAccounts(const Database& db);
    void loadAll(Database& db);


    //функции для дат
    Date readDate(const std::string& prompt);


    //функции для тарифов
    std::shared_ptr<Tariff> createTariff(int type);
    std::shared_ptr<Tariff> readTariff(std::istream& in);


    //функции для клиентов
    std::shared_ptr<Client> readClient(std::istream& in);


    //функции для аккаунтов
    std::shared_ptr<Account> readAccount(std::istream& in);
    std::shared_ptr<Account> loginUser(Database& db);
    std::shared_ptr<Account> createAccount(Database& db, int role);
    void registerUser(Database& db);


    //функции для работы с тарифами
    void printTariffs(const std::vector<std::shared_ptr<Tariff>>& list);
    void showTariffs(Database& db);
    void fillTariff(Database& db, Tariff& tariff);
    void addTariff(Database& db);
    void editTariff(Database& db);
    void deleteTariff(Database& db);
    void searchTariffs(Database& db);
    void filterTariffs(Database& db);
    bool tariffByName(const std::shared_ptr<Tariff>& a, const std::shared_ptr<Tariff>& b);
    bool tariffByFee(const std::shared_ptr<Tariff>& a, const std::shared_ptr<Tariff>& b);
    void sortTariffs(Database& db);


    //функции для работы с клиентами
    std::string tariffName(const Database& db, int tariffId);
    void printClients(const std::vector<std::shared_ptr<Client>>& list, const Database& db);
    void showClients(Database& db);
    std::shared_ptr<Client> findClient(const Database& db, int id);
    std::shared_ptr<Client> findClient(const Database& db, const std::string& phone);
    std::shared_ptr<Client> chooseClient(const Database& db);
    int askTariffId(const Database& db);
    std::string askPhone(const Database& db, int exceptId);
    void addClient(Database& db);
    void editClient(Database& db);
    void deleteClient(Database& db);
    void searchClients(Database& db);
    void filterClients(Database& db);
    bool clientByName(const std::shared_ptr<Client>& a, const std::shared_ptr<Client>& b);
    bool clientByBalance(const std::shared_ptr<Client>& a, const std::shared_ptr<Client>& b);
    bool clientByDate(const std::shared_ptr<Client>& a, const std::shared_ptr<Client>& b);
    void sortClients(Database& db);
    void topUpClient(Database& db);
    void setUsage(Database& db);


    //функции для счёта и отчётов
    void createBill(Database& db);
    void showReport(Database& db);
    void saveReport(TariffStats stats);


    //функции для работы с пользователями
    void showUsers(Database& db);
    void addUser(Database& db);
    void deleteUser(Database& db);
    void changePassword(Database& db);


    //функции для меню
    void runAction(void (*action)(Database&), Database& db);
    void mainMenu(Database& db);
    void tariffsMenu(Database& db);
    void clientsMenu(Database& db);
    void usersMenu(Database& db);


    //шаблонные функции

    template <typename T>
    void saveToFile(const std::vector<std::shared_ptr<T>>& list, const std::string& fileName) {

        std::ofstream out(fileName);

        if (!out.is_open())
            throw fileException("Не удалось открыть файл для записи:" + fileName);

        for (const auto& item : list)
            out << *item << '\n';

        if (out.fail())
            throw fileException("Ошибка записи в файл:" + fileName);
    }

    //нужен чтоюы прочитать объекты из файла, reader - функция, создающая объект из одной строки
    template <typename T, typename Reader>
    void loadFromFile(std::vector<std::shared_ptr<T>>& list, const std::string& fileName, Reader reader) {
        std::ifstream in(fileName);

        if (!in.is_open())
            return;

        list.clear();

        std::string line;
        int lineNumber = 0;

        while (std::getline(in, line)) {

            lineNumber++;

            if (line.empty())
                continue;

            std::istringstream ss(line);

            try {
                list.push_back(reader(ss));
            }

            catch (const myException& e) {
                throw fileException("Файл " + fileName + ", строка " + std::to_string(lineNumber) + ":" + e.what());
            }

        }
    }

    template <typename T>
    int nextId(const std::vector<std::shared_ptr<T>>& list) {
        int maxId = 0;
        for (const auto& item : list)
            if (item->getId() > maxId)
                maxId = item->getId();
        return maxId + 1;
    }


    template <typename T>
    T readNumber(const std::string& prompt, T minValue, T maxValue) {
        while (true) {

            std::cout << prompt;
            std::istringstream ss(inputLine());

            T value;
            char extra;

            if ((ss >> value) && !(ss >> extra) && value >= minValue && value <= maxValue) //число прочитано, после него нет лишних символов и оно в нужном диапазоне
                return value;

            std::cout << "Ошибка: введите число от " << minValue << " до " << maxValue << std::endl;
        }
    }


    //поиск записи по id
    template <typename T>
    std::shared_ptr<T> findById(const std::vector<std::shared_ptr<T>>& list, int id) {
        for (const auto& item : list) {
            if (item->getId() == id)
                return item;
        }



        throw myException("Запись с ID " + std::to_string(id) + " не найдена");
    }


    //удаление записи по id
    template <typename T>
    void removeById(std::vector<std::shared_ptr<T>>& list, int id) {
        for (size_t i = 0; i < list.size(); i++) {

            if (list[i]->getId() == id) {
                list.erase(list.begin() + i);
                return;
            }

        }

    }





}