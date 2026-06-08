#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <optional>
#include <limits>

class Author {
private:
   std::string firstName;
   std::string lastName;

public:
   Author(std::string firstName, std::string lastName)
       : firstName(std::move(firstName)), lastName(std::move(lastName)) {}

   std::string getFullName()  const { return firstName + " " + lastName; }
   std::string getFirstName() const { return firstName; }
   std::string getLastName()  const { return lastName; }
};

class Book {
private:
   int         id;
   std::string title;
   Author      author;
   bool        isBorrowed;
   std::string borrowedBy;

public:
   Book(int id, std::string title, Author author,
        bool isBorrowed = false, std::string borrowedBy = "")
       : id(id), title(std::move(title)), author(std::move(author)),
         isBorrowed(isBorrowed), borrowedBy(std::move(borrowedBy)) {}

   int         getId()         const { return id; }
   std::string getTitle()      const { return title; }
   Author      getAuthor()     const { return author; }
   bool        getIsBorrowed() const { return isBorrowed; }
   std::string getBorrowedBy() const { return borrowedBy; }

   void setBorrowed(bool status, const std::string& login = "") {
       isBorrowed = status;
       borrowedBy = login;
   }

   void display() const {
       std::cout << "ID: "     << id
                 << " | Tytul: " << title
                 << " | Autor: " << author.getFullName()
                 << " | Status: "
                 << (isBorrowed ? "Wypozyczona przez: " + borrowedBy : "Dostepna")
                 << "\n";
   }
};

enum class Role { ADMIN, EMPLOYEE, USER };

class User {
private:
   std::string login;
   std::string password;
   Role        role;

public:
   User(std::string login, std::string password, Role role)
       : login(std::move(login)), password(std::move(password)), role(role) {}

   std::string getLogin()    const { return login; }
   std::string getPassword() const { return password; }
   Role        getRole()     const { return role; }

   std::string roleToString() const {
       if (role == Role::ADMIN)    return "admin";
       if (role == Role::EMPLOYEE) return "pracownik";
       return "uzytkownik";
   }

   static Role roleFromString(const std::string& s) {
       if (s == "admin")     return Role::ADMIN;
       if (s == "pracownik") return Role::EMPLOYEE;
       return Role::USER;
   }

   std::string toFileLine() const {
       return login + ";" + password + ";" + roleToString();
   }
};

class AuthManager {
private:
   std::vector<User> users;

   const std::string ADMIN_LOGIN    = "admin";
   const std::string ADMIN_PASSWORD = "admin123";

   void saveToFile() const {
       std::ofstream file("users.txt");
       for (const auto& u : users)
           file << u.toFileLine() << "\n";
   }

   void loadFromFile() {
       users.clear();
       std::ifstream file("users.txt");
       if (!file.good()) return;
       std::string line;
       while (std::getline(file, line)) {
           if (line.empty()) continue;
           std::stringstream ss(line);
           std::string login, password, roleStr;
           std::getline(ss, login,    ';');
           std::getline(ss, password, ';');
           std::getline(ss, roleStr);
           if (login.empty() || password.empty() || roleStr.empty()) continue;
           users.emplace_back(login, password, User::roleFromString(roleStr));
       }
   }

   bool loginExists(const std::string& login) const {
       for (const auto& u : users)
           if (u.getLogin() == login) return true;
       return false;
   }

public:
   AuthManager() { loadFromFile(); }

   std::optional<User> login(const std::string& loginStr,
                             const std::string& password) {
       if (loginStr == ADMIN_LOGIN && password == ADMIN_PASSWORD
               && !loginExists(ADMIN_LOGIN)) {
           std::cout << "To Twoje pierwsze logowanie jako admin.\n";
           std::cout << "Ustaw nowe haslo: ";
           std::string newPass;
           std::cin >> newPass;
           std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
           users.emplace_back(ADMIN_LOGIN, newPass, Role::ADMIN);
           saveToFile();
           std::cout << "Konto admina utworzone!\n";
           return users.back();
       }

       for (const auto& u : users)
           if (u.getLogin() == loginStr && u.getPassword() == password)
               return u;

       return std::nullopt;
   }

   bool registerUser(const std::string& login,
                     const std::string& password, Role role) {
       if (loginExists(login)) {
           std::cout << "Login jest juz zajety.\n";
           return false;
       }
       users.emplace_back(login, password, role);
       saveToFile();
       return true;
   }

   void showUsers() const {
       std::cout << "\n--- Lista uzytkownikow ---\n";
       for (const auto& u : users)
           std::cout << u.getLogin() << " | " << u.roleToString() << "\n";
   }

   void deleteUser(const std::string& login) {
       for (auto it = users.begin(); it != users.end(); ++it) {
           if (it->getLogin() == login) {
               users.erase(it);
               saveToFile();
               std::cout << "Usunieto uzytkownika.\n";
               return;
           }
       }
       std::cout << "Nie znaleziono uzytkownika.\n";
   }
};

class Library {
private:
   std::vector<Book> books;
   int nextId = 1;

public:
   Library()  { loadFromFile(); }
   ~Library() {
       std::sort(books.begin(), books.end(), [](const Book& a, const Book& b){ return a.getId() < b.getId(); });
       saveToFile();
   }

   const std::vector<Book>& getBooks() const { return books; }

   const Book* findById(int id) const {
       for (const auto& b : books)
           if (b.getId() == id) return &b;
       return nullptr;
   }

   Book* findById(int id) {
       for (auto& b : books)
           if (b.getId() == id) return &b;
       return nullptr;
   }

   bool addBook(const std::string& title,
                const std::string& firstName,
                const std::string& lastName) {
       if (title.empty()) return false;
       books.emplace_back(nextId, title, Author(firstName, lastName));
       ++nextId;
       return true;
   }

   bool deleteBook(int id) {
       for (auto it = books.begin(); it != books.end(); ++it) {
           if (it->getId() == id) {
               if (it->getIsBorrowed()) return false;
               books.erase(it);
               return true;
           }
       }
       return false;
   }

   bool isBorrowed(int id) const {
       const Book* b = findById(id);
       return b && b->getIsBorrowed();
   }

   bool borrowBook(int id, const std::string& userLogin) {
       Book* b = findById(id);
       if (!b || b->getIsBorrowed()) return false;
       b->setBorrowed(true, userLogin);
       return true;
   }

   bool returnBook(int id, const std::string& userLogin) {
       Book* b = findById(id);
       if (!b || b->getBorrowedBy() != userLogin) return false;
       b->setBorrowed(false);
       return true;
   }

   std::size_t count() const { return books.size(); }

   void sort(int mode) {
       switch (mode) {
           case 1:
               std::sort(books.begin(), books.end(),
                   [](const Book& a, const Book& b){ return a.getId() < b.getId(); });
               break;
           case 2:
               std::sort(books.begin(), books.end(),
                   [](const Book& a, const Book& b){ return a.getId() > b.getId(); });
               break;
           case 3:
               std::sort(books.begin(), books.end(),
                   [](const Book& a, const Book& b){ return a.getTitle() < b.getTitle(); });
               break;
           case 4:
               std::sort(books.begin(), books.end(),
                   [](const Book& a, const Book& b){ return a.getTitle() > b.getTitle(); });
               break;
           case 5:
               std::sort(books.begin(), books.end(),
                   [](const Book& a, const Book& b){
                       return a.getAuthor().getLastName() < b.getAuthor().getLastName();
                   });
               break;
           case 6:
               std::sort(books.begin(), books.end(),
                   [](const Book& a, const Book& b){
                       return a.getIsBorrowed() < b.getIsBorrowed();
                   });
               break;
           case 7:
               std::sort(books.begin(), books.end(),
                   [](const Book& a, const Book& b){
                       return a.getIsBorrowed() > b.getIsBorrowed();
                   });
               break;
           default:
               break;
       }
   }

   void saveToFile() const {
       std::ofstream file("books.txt");
       for (const auto& b : books) {
           file << b.getId()                << ";"
                << b.getTitle()                 << ";"
                << b.getAuthor().getFirstName() << ";"
                << b.getAuthor().getLastName()  << ";"
                << b.getIsBorrowed()            << ";"
                << b.getBorrowedBy()            << "\n";
       }
   }

   void loadFromFile() {
       books.clear();
       std::ifstream file("books.txt");
       if (!file.good()) return;
       std::string line;
       while (std::getline(file, line)) {
           if (line.empty()) continue;
           std::stringstream ss(line);
           std::string idStr, title, first, last, borrowedStr, borrowedBy;
           std::getline(ss, idStr,       ';');
           std::getline(ss, title,       ';');
           std::getline(ss, first,       ';');
           std::getline(ss, last,        ';');
           std::getline(ss, borrowedStr, ';');
           std::getline(ss, borrowedBy);
           if (idStr.empty() || title.empty() || first.empty() || last.empty())
               continue;
           int id = std::stoi(idStr);
           bool borrowed = (borrowedStr == "1");
           books.emplace_back(id, title, Author(first, last), borrowed, borrowedBy);
           nextId = std::max(nextId, id + 1);
       }
   }
};

class LibraryUI {
private:
   Library& lib;

   void showBooks() const {
       if (lib.getBooks().empty()) { std::cout << "Brak ksiazek.\n"; return; }
       for (const auto& b : lib.getBooks()) b.display();
   }

   void sortingMenu() {
       if (lib.getBooks().empty()) {
           std::cout << "Brak ksiazek do posortowania.\n";
           return;
       }
       std::cout << "\n--- WYBIERZ TRYB SORTOWANIA ---\n"
                 << "1. Po ID (rosnaco)\n"
                 << "2. Po ID (malejaco)\n"
                 << "3. Po tytule (A-Z)\n"
                 << "4. Po tytule (Z-A)\n"
                 << "5. Po nazwisku autora (A-Z)\n"
                 << "6. Po statusie (najpierw dostepne)\n"
                 << "7. Po statusie (najpierw wypozyczone)\n"
                 << "Wybor: ";
       int choice; std::cin >> choice;
       std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
       lib.sort(choice);

       const char* msgs[] = {
           "Posortowano po ID rosnaco.",
           "Posortowano po ID malejaco.",
           "Posortowano po tytule (A-Z).",
           "Posortowano po tytule (Z-A).",
           "Posortowano po nazwisku autora.",
           "Posortowano: najpierw dostepne.",
           "Posortowano: najpierw wypozyczone."
       };
       if (choice >= 1 && choice <= 7)
           std::cout << msgs[choice - 1] << "\n";
       else
           std::cout << "Niepoprawny wybor. Nie posortowano.\n";
   }

public:
   explicit LibraryUI(Library& lib) : lib(lib) {}

   void employeeMenu() {
       int choice;
       do {
           std::cout << "\n=== MENU PRACOWNIKA ===\n"
                     << "1. Dodaj ksiazke\n"
                     << "2. Usun ksiazke\n"
                     << "3. Pokaz ksiazki\n"
                     << "4. Liczba ksiazek\n"
                     << "5. Pokaz ksiazke po ID\n"
                     << "6. Sortuj ksiazki\n"
                     << "0. Wyjdz\n"
                     << "Wybor: ";
           std::cin >> choice;
           std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

           switch (choice) {
               case 1: {
                   std::string title, first, last;
                   std::cout << "Podaj tytul: ";
                   std::getline(std::cin, title);
                   std::cout << "Podaj imie autora: ";
                   std::getline(std::cin, first);
                   std::cout << "Podaj nazwisko autora: ";
                   std::getline(std::cin, last);
                   if (lib.addBook(title, first, last))
                       std::cout << "Dodano ksiazke!\n";
                   else
                       std::cout << "Tytul nie moze byc pusty!\n";
                   break;
               }
               case 2: {
                   int id;
                   std::cout << "Podaj ID do usuniecia: ";
                   std::cin >> id;
                   std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                   if (lib.isBorrowed(id)) {
                       std::cout << "Nie mozna usunac wypozyczonej ksiazki.\n";
                       break;
                   }
                   char confirm;
                   std::cout << "Czy na pewno usunac ksiazke? (t/n): ";
                   std::cin >> confirm;
                   std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                   if (confirm != 't' && confirm != 'T') {
                       std::cout << "Anulowano.\n";
                       break;
                   }
                   if (lib.deleteBook(id))
                       std::cout << "Usunieto ksiazke.\n";
                   else
                       std::cout << "Nie znaleziono ksiazki.\n";
                   break;
               }
               case 3: showBooks();                                   break;
               case 4: std::cout << "Liczba ksiazek: "
                                 << lib.count() << "\n";           break;
               case 5: {
                   int id;
                   std::cout << "Podaj ID ksiazki: ";
                   std::cin >> id;
                   std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                   const Book* b = lib.findById(id);
                   if (b) b->display();
                   else   std::cout << "Nie znaleziono ksiazki.\n";
                   break;
               }
               case 6: sortingMenu(); break;
           }
       } while (choice != 0);
   }

   void userMenu(const std::string& userLogin) {
       int choice;
       do {
           std::cout << "\n=== MENU UZYTKOWNIKA ===\n"
                     << "1. Przegladaj ksiazki\n"
                     << "2. Sortuj ksiazki przed przegladaniem\n"
                     << "3. Wypozycz ksiazke\n"
                     << "4. Oddaj ksiazke\n"
                     << "0. Wyjdz\n"
                     << "Wybor: ";
           std::cin >> choice;
           std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

           switch (choice) {
               case 1: showBooks();   break;
               case 2: sortingMenu(); break;
               case 3: {
                   showBooks();
                   int id;
                   std::cout << "Podaj ID ksiazki do wypozyczenia: ";
                   std::cin >> id;
                   std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                   const Book* b = lib.findById(id);
                   if (!b) {
                       std::cout << "Nie znaleziono ksiazki.\n";
                   } else if (b->getIsBorrowed()) {
                       std::cout << "Ta ksiazka jest juz wypozyczona przez: "
                                 << b->getBorrowedBy() << "\n";
                   } else {
                       lib.borrowBook(id, userLogin);
                       std::cout << "Wypozyczono ksiazke: " << b->getTitle() << "\n";
                   }
                   break;
               }
               case 4: {
                   std::cout << "\n--- Twoje wypozyczone ksiazki ---\n";
                   bool any = false;
                   for (const auto& b : lib.getBooks())
                       if (b.getBorrowedBy() == userLogin) { b.display(); any = true; }
                   if (!any) {
                       std::cout << "Nie masz zadnych wypozyczonych ksiazek.\n";
                       break;
                   }
                   int id;
                   std::cout << "Podaj ID ksiazki do oddania: ";
                   std::cin >> id;
                   std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                   if (lib.returnBook(id, userLogin))
                       std::cout << "Oddano ksiazke.\n";
                   else
                       std::cout << "Nie mozesz oddac tej ksiazki (cudza lub nie istnieje).\n";
                   break;
               }
           }
       } while (choice != 0);
   }
};

void showAuthors() {
   std::cout << "\n=== INFORMACJE O AUTORACH ===\n"
             << "Projekt: System Biblioteczny\n"
             << "Przedmiot: Programowanie Obiektowe 1\n\n"
             << "1. Imie Nazwisko\n"
             << "2. Imie Nazwisko\n"
             << "3. Imie Nazwisko\n"
             << "4. Imie Nazwisko\n";
}

void adminMenu(AuthManager& auth) {
   int choice;
   do {
       std::cout << "\n=== PANEL ADMINA ===\n"
                 << "1. Pokaz uzytkownikow\n"
                 << "2. Usun uzytkownika\n"
                 << "0. Wyjdz\n"
                 << "Wybor: ";
       std::cin >> choice;
       std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
       if (choice == 1) {
           auth.showUsers();
       } else if (choice == 2) {
           std::string login;
           std::cout << "Login do usuniecia: ";
           std::cin >> login;
           std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
           auth.deleteUser(login);
       }
   } while (choice != 0);
}

int main() {
   Library    library;
   LibraryUI  libraryUI(library);
   AuthManager auth;

   int choice;
   do {
       std::cout << "\n=== SYSTEM BIBLIOTEKI ===\n"
                 << "1. Zaloguj sie\n"
                 << "2. Zarejestruj sie\n"
                 << "0. Wyjdz\n"
                 << "Wybor: ";
       std::cin >> choice;
       std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

       if (choice == 1) {
           std::string loginStr, password;
           std::cout << "Login: "; std::cin >> loginStr;
           std::cout << "Haslo: "; std::cin >> password;
           std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

           std::optional<User> user = auth.login(loginStr, password);
           if (!user) { std::cout << "Niepoprawny login lub haslo.\n"; continue; }

           std::cout << "Witaj, " << user->getLogin() << "!\n";

           if (user->getRole() == Role::ADMIN) {
               adminMenu(auth);
           } else if (user->getRole() == Role::EMPLOYEE) {
               libraryUI.employeeMenu();
           } else {
               libraryUI.userMenu(user->getLogin());
           }

       } else if (choice == 2) {
           std::string loginStr, password;
           std::cout << "Login: "; std::cin >> loginStr;
           std::cout << "Haslo: "; std::cin >> password;
           std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

           int roleChoice;
           std::cout << "Wybierz role:\n1. Uzytkownik\n2. Pracownik\nWybor: ";
           std::cin >> roleChoice;
           std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

           Role role = (roleChoice == 2) ? Role::EMPLOYEE : Role::USER;
           if (auth.registerUser(loginStr, password, role))
               std::cout << "Zarejestrowano!\n";
       }

   } while (choice != 0);

   return 0;
}

