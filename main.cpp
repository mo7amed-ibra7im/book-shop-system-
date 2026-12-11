#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <memory>
#include <ctime>
#include <limits>

using namespace std;

// -------------------- Data Model --------------------
class Book {
private:
    string isbn, title, author, category;
    double price;
    int quantity;

public:
    Book() : price(0), quantity(0) {}
    Book(string i, string t, string a, string c, double p, int q)
        : isbn(i), title(t), author(a), category(c), price(p), quantity(q) {}

    string getISBN() const { return isbn; }
    string getTitle() const { return title; }
    string getAuthor() const { return author; }
    string getCategory() const { return category; }
    double getPrice() const { return price; }
    int getQuantity() const { return quantity; }

    void setTitle(const string& v) { title = v; }
    void setAuthor(const string& v) { author = v; }
    void setCategory(const string& v) { category = v; }
    void setPrice(double v) { if (v >= 0) price = v; }
    void setQuantity(int v) { if (v >= 0) quantity = v; }

    bool reduceStock(int amount) {
        if (amount <= 0 || amount > quantity) return false;
        quantity -= amount;
        return true;
    }
};

class Customer {
private:
    string name, phone;
public:
    Customer() = default;
    Customer(string n, string p) : name(n), phone(p) {}
    string getName() const { return name; }
    string getPhone() const { return phone; }
};

struct OrderItem {
    string isbn;
    string title;
    int quantity;
    double unitPrice;
    double subtotal() const { return quantity * unitPrice; }
};

class Sale {
private:
    string dateTime, customerName;
    vector<OrderItem> items;
    double total = 0;

public:
    Sale(string customer, const vector<OrderItem>& orderItems)
        : dateTime(currentDateTime()), customerName(customer), items(orderItems) {
        for (const auto& item : items) total += item.subtotal();
    }

    static string currentDateTime() {
        time_t now = time(nullptr);
        tm* local = localtime(&now);
        ostringstream out;
        out << put_time(local, "%Y-%m-%d %H:%M:%S");
        return out.str();
    }

    double getTotal() const { return total; }
    const vector<OrderItem>& getItems() const { return items; }

    void printReceipt() const {
        cout << "\n========== BOOKSHOP RECEIPT ==========\n";
        cout << "Date: " << dateTime << "\nCustomer: " << customerName << "\n";
        cout << "--------------------------------------\n";
        for (const auto& item : items) {
            cout << item.title << " x " << item.quantity
                 << " = " << fixed << setprecision(2) << item.subtotal() << " EGP\n";
        }
        cout << "--------------------------------------\n";
        cout << "TOTAL: " << fixed << setprecision(2) << total << " EGP\n";
        cout << "======================================\n";
    }

    void save(ofstream& out) const {
        out << quoted(dateTime) << ' ' << quoted(customerName) << ' '
            << fixed << setprecision(2) << total << ' ' << items.size();
        for (const auto& item : items) {
            out << ' ' << quoted(item.isbn) << ' ' << quoted(item.title)
                << ' ' << item.quantity << ' ' << item.unitPrice;
        }
        out << '\n';
    }
};

// -------------------- Inventory --------------------
class Inventory {
private:
    vector<Book> books;

public:
    bool addBook(const Book& book) {
        if (findBook(book.getISBN()) != nullptr) return false;
        books.push_back(book);
        return true;
    }

    Book* findBook(const string& isbn) {
        for (auto& book : books)
            if (book.getISBN() == isbn) return &book;
        return nullptr;
    }

    const vector<Book>& getBooks() const { return books; }

    bool deleteBook(const string& isbn) {
        auto it = remove_if(books.begin(), books.end(),
            [&](const Book& b) { return b.getISBN() == isbn; });
        if (it == books.end()) return false;
        books.erase(it, books.end());
        return true;
    }

    void displayBooks() const {
        if (books.empty()) { cout << "No books in inventory.\n"; return; }
        cout << "\n" << left << setw(16) << "ISBN" << setw(25) << "Title"
             << setw(20) << "Author" << setw(15) << "Category"
             << setw(12) << "Price" << "Qty\n";
        cout << string(100, '-') << "\n";
        for (const auto& b : books) {
            cout << left << setw(16) << b.getISBN()
                 << setw(25) << b.getTitle().substr(0, 23)
                 << setw(20) << b.getAuthor().substr(0, 18)
                 << setw(15) << b.getCategory().substr(0, 13)
                 << setw(12) << fixed << setprecision(2) << b.getPrice()
                 << b.getQuantity();
            if (b.getQuantity() <= 3) cout << "  [LOW STOCK]";
            cout << '\n';
        }
    }

    void searchBooks(const string& keyword) const {
        bool found = false;
        for (const auto& b : books) {
            if (b.getTitle().find(keyword) != string::npos ||
                b.getAuthor().find(keyword) != string::npos ||
                b.getISBN().find(keyword) != string::npos ||
                b.getCategory().find(keyword) != string::npos) {
                cout << b.getTitle() << " | " << b.getAuthor()
                     << " | ISBN: " << b.getISBN() << " | "
                     << b.getPrice() << " EGP | Qty: " << b.getQuantity() << '\n';
                found = true;
            }
        }
        if (!found) cout << "No matching books found.\n";
    }

    void load(const string& filename) {
        ifstream in(filename);
        if (!in) return;
        books.clear();
        string isbn, title, author, category;
        double price;
        int quantity;
        while (in >> quoted(isbn) >> quoted(title) >> quoted(author)
                  >> quoted(category) >> price >> quantity) {
            books.emplace_back(isbn, title, author, category, price, quantity);
        }
    }

    void save(const string& filename) const {
        ofstream out(filename);
        for (const auto& b : books) {
            out << quoted(b.getISBN()) << ' ' << quoted(b.getTitle()) << ' '
                << quoted(b.getAuthor()) << ' ' << quoted(b.getCategory()) << ' '
                << b.getPrice() << ' ' << b.getQuantity() << '\n';
        }
    }
};

// -------------------- Users: Inheritance + Polymorphism --------------------
class User {
protected:
    string username;
public:
    explicit User(string u) : username(u) {}
    virtual ~User() = default;
    virtual bool canManageInventory() const = 0; // Abstraction
    virtual string roleName() const = 0;
    string getUsername() const { return username; }
};

class Admin : public User {
public:
    using User::User;
    bool canManageInventory() const override { return true; }
    string roleName() const override { return "Admin"; }
};

class Cashier : public User {
public:
    using User::User;
    bool canManageInventory() const override { return false; }
    string roleName() const override { return "Cashier"; }
};

// -------------------- Storage --------------------
class StorageManager {
public:
    static void saveCustomers(const vector<Customer>& customers) {
        ofstream out("customers.txt");
        for (const auto& c : customers)
            out << quoted(c.getName()) << ' ' << quoted(c.getPhone()) << '\n';
    }

    static vector<Customer> loadCustomers() {
        vector<Customer> result;
        ifstream in("customers.txt");
        string name, phone;
        while (in >> quoted(name) >> quoted(phone))
            result.emplace_back(name, phone);
        return result;
    }

    static void appendSale(const Sale& sale) {
        ofstream out("sales.txt", ios::app);
        sale.save(out);
    }
};

// -------------------- Application --------------------
class BookshopApp {
private:
    Inventory inventory;
    vector<Customer> customers;
    unique_ptr<User> currentUser;

    static string readLine(const string& prompt) {
        cout << prompt;
        string value;
        getline(cin, value);
        return value;
    }

    static int readInt(const string& prompt) {
        while (true) {
            cout << prompt;
            string line;
            getline(cin, line);
            stringstream ss(line);
            int value;
            char extra;
            if (ss >> value && !(ss >> extra)) return value;
            cout << "Please enter a valid whole number.\n";
        }
    }

    static double readDouble(const string& prompt) {
        while (true) {
            cout << prompt;
            string line;
            getline(cin, line);
            stringstream ss(line);
            double value;
            char extra;
            if (ss >> value && !(ss >> extra) && value >= 0) return value;
            cout << "Please enter a valid non-negative number.\n";
        }
    }

    void addBook() {
        string isbn = readLine("ISBN: ");
        string title = readLine("Title: ");
        string author = readLine("Author: ");
        string category = readLine("Category: ");
        double price = readDouble("Price (EGP): ");
        int qty = readInt("Quantity: ");
        if (qty < 0) { cout << "Quantity cannot be negative.\n"; return; }
        if (inventory.addBook(Book(isbn, title, author, category, price, qty)))
            cout << "Book added successfully.\n";
        else cout << "A book with this ISBN already exists.\n";
        inventory.save("books.txt");
    }

    void editBook() {
        string isbn = readLine("Enter ISBN of book to edit: ");
        Book* b = inventory.findBook(isbn);
        if (!b) { cout << "Book not found.\n"; return; }
        string value;
        value = readLine("New title (press Enter to keep current): ");
        if (!value.empty()) b->setTitle(value);
        value = readLine("New author (press Enter to keep current): ");
        if (!value.empty()) b->setAuthor(value);
        value = readLine("New category (press Enter to keep current): ");
        if (!value.empty()) b->setCategory(value);
        value = readLine("New price (press Enter to keep current): ");
        if (!value.empty()) {
            try { double p = stod(value); if (p >= 0) b->setPrice(p); else cout << "Invalid price; unchanged.\n"; }
            catch (...) { cout << "Invalid price; unchanged.\n"; }
        }
        value = readLine("New quantity (press Enter to keep current): ");
        if (!value.empty()) {
            try { int q = stoi(value); if (q >= 0) b->setQuantity(q); else cout << "Invalid quantity; unchanged.\n"; }
            catch (...) { cout << "Invalid quantity; unchanged.\n"; }
        }
        inventory.save("books.txt");
        cout << "Book updated.\n";
    }

    void deleteBook() {
        string isbn = readLine("ISBN to delete: ");
        if (inventory.deleteBook(isbn)) {
            inventory.save("books.txt");
            cout << "Book deleted.\n";
        } else cout << "Book not found.\n";
    }

    void addCustomer() {
        string name = readLine("Customer name: ");
        string phone = readLine("Phone: ");
        if (name.empty()) { cout << "Name cannot be empty.\n"; return; }
        customers.emplace_back(name, phone);
        StorageManager::saveCustomers(customers);
        cout << "Customer registered.\n";
    }

    void listCustomers() const {
        if (customers.empty()) { cout << "No customers registered.\n"; return; }
        for (size_t i = 0; i < customers.size(); ++i)
            cout << i + 1 << ". " << customers[i].getName()
                 << " | " << customers[i].getPhone() << '\n';
    }

    void makeSale() {
        string customer = readLine("Customer name (or walk-in): ");
        vector<OrderItem> items;
        while (true) {
            string isbn = readLine("Book ISBN (or 0 to finish): ");
            if (isbn == "0") break;
            Book* book = inventory.findBook(isbn);
            if (!book) { cout << "Book not found.\n"; continue; }
            int qty = readInt("Quantity: ");
            if (qty <= 0 || qty > book->getQuantity()) {
                cout << "Invalid quantity or insufficient stock.\n";
                continue;
            }
            book->reduceStock(qty);
            items.push_back({book->getISBN(), book->getTitle(), qty, book->getPrice()});
            cout << "Added to sale.\n";
        }
        if (items.empty()) { cout << "Sale cancelled: no items selected.\n"; return; }
        Sale sale(customer.empty() ? "Walk-in" : customer, items);
        sale.printReceipt();
        StorageManager::appendSale(sale);
        inventory.save("books.txt");
    }

    void showReports() const {
        ifstream in("sales.txt");
        if (!in) { cout << "No sales recorded yet.\n"; return; }
        double totalRevenue = 0;
        int transactions = 0;
        string date, customer;
        double total;
        size_t count;
        while (in >> quoted(date) >> quoted(customer) >> total >> count) {
            totalRevenue += total;
            ++transactions;
            for (size_t i = 0; i < count; ++i) {
                string isbn, title;
                int qty;
                double price;
                in >> quoted(isbn) >> quoted(title) >> qty >> price;
            }
        }
        cout << "\n========== SALES REPORT ==========\n";
        cout << "Number of sales: " << transactions << '\n';
        cout << "Total revenue: " << fixed << setprecision(2) << totalRevenue << " EGP\n";
        cout << "==================================\n";
    }

    void menu() {
        while (true) {
            cout << "\n========== BOOKSHOP MANAGEMENT ==========\n";
            cout << "Logged in: " << currentUser->getUsername()
                 << " (" << currentUser->roleName() << ")\n";
            cout << "1. View inventory\n2. Search books\n3. Register customer\n"
                 << "4. List customers\n5. Make a sale\n";
            if (currentUser->canManageInventory())
                cout << "6. Add book\n7. Edit book\n8. Delete book\n9. Sales report\n";
            cout << "0. Save and exit\n";
            int choice = readInt("Choose: ");
            switch (choice) {
                case 1: inventory.displayBooks(); break;
                case 2: inventory.searchBooks(readLine("Search title/author/ISBN/category: ")); break;
                case 3: addCustomer(); break;
                case 4: listCustomers(); break;
                case 5: makeSale(); break;
                case 6:
                    if (currentUser->canManageInventory()) addBook();
                    else cout << "Access denied.\n";
                    break;
                case 7:
                    if (currentUser->canManageInventory()) editBook();
                    else cout << "Access denied.\n";
                    break;
                case 8:
                    if (currentUser->canManageInventory()) deleteBook();
                    else cout << "Access denied.\n";
                    break;
                case 9:
                    if (currentUser->canManageInventory()) showReports();
                    else cout << "Access denied.\n";
                    break;
                case 0:
                    inventory.save("books.txt");
                    StorageManager::saveCustomers(customers);
                    cout << "Data saved. Goodbye!\n";
                    return;
                default: cout << "Invalid choice.\n";
            }
        }
    }

public:
    void run() {
        inventory.load("books.txt");
        customers = StorageManager::loadCustomers();

        cout << "===== BOOKSHOP MANAGEMENT SYSTEM =====\n";
        cout << "Demo accounts:\nAdmin: admin / admin123\nCashier: cashier / cash123\n";
        string username = readLine("Username: ");
        string password = readLine("Password: ");

        if (username == "admin" && password == "admin123")
            currentUser = make_unique<Admin>(username);
        else if (username == "cashier" && password == "cash123")
            currentUser = make_unique<Cashier>(username);
        else {
            cout << "Invalid login.\n";
            return;
        }
        menu();
    }
};

int main() {
    BookshopApp app;
    app.run();
    return 0;
}
