
#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
#include <sstream>
#include <ctime>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <cstdio>

using namespace std;

// ================= SETTINGS =================

const string PRODUCT_FILE = "products.txt";
const string SALES_FILE = "sales.txt";
const string INVOICE_FILE = "invoices.txt";

const int MAX_ADMIN_ATTEMPTS = 3;
int failedAdminAttempts = 0;
bool adminLocked = false;
const double TAX_RATE = 5.0;

// ================= DATA STRUCTURES =================

struct Product {
    int id;
    string name;
    double price;
    int stock;
    double discount;
};

struct CartItem {
    Product product;
    int quantity;
};

// ================= INPUT FUNCTIONS =================

int readInt(string message) {
    string line;
    int value;
    while (true) {
        cout << message;
        getline(cin, line);

        stringstream ss(line);
        char extra;

        if (ss >> value && !(ss >> extra))
            return value;

        cout << "Invalid input! Enter a whole number.\n";
    }
}

double readDouble(string message) {
    string line;
    double value;

    while (true) {
        cout << message;
        getline(cin, line);

        stringstream ss(line);
        char extra;

        if (ss >> value && !(ss >> extra) && isfinite(value))
            return value;

        cout << "Invalid input! Enter a valid number.\n";
    }
}

string readText(string message) {
    string value;

    while (true) {
        cout << message;
        getline(cin, value);

        if (!value.empty())
            return value;

        cout << "This field cannot be empty.\n";
    }
}

void pauseScreen() {
    cout << "\nPress Enter to continue...";
    string temp;
    getline(cin, temp);
}

string currentDateTime() {
    time_t now = time(nullptr);
    tm* local = localtime(&now);

    if (!local)
        return "Unknown date";

    stringstream ss;
    ss << put_time(local, "%d-%m-%Y %H:%M:%S");
    return ss.str();
}

void line() {
    cout << "============================================================\n";
}

// ================= FILE HANDLING =================

vector<Product> loadProducts() {
    vector<Product> products;
    ifstream file(PRODUCT_FILE);

    if (!file.is_open()) {
        // A missing file is normal on the first run.
        cerr << "Notice: Product file could not be opened. "
             << "Inventory may be empty.\n";
        return products;
    }

    string record;
    int lineNumber = 0;

    while (getline(file, record)) {
        ++lineNumber;
        if (record.empty())
            continue;

        stringstream ss(record);
        Product p;
        char extra;

        if (!(ss >> p.id >> quoted(p.name) >> p.price
                 >> p.stock >> p.discount) || (ss >> extra)) {
            cerr << "Warning: Invalid product record at line "
                 << lineNumber << ". Record skipped.\n";
            continue;
        }

        if (p.id <= 0 || p.name.empty() || !isfinite(p.price) ||
            p.price < 0 || p.stock < 0 || !isfinite(p.discount) ||
            p.discount < 0 || p.discount > 100) {
            cerr << "Warning: Unsafe product values at line "
                 << lineNumber << ". Record skipped.\n";
            continue;
        }

        products.push_back(p);
    }

    if (file.bad())
        cerr << "Error: A problem occurred while reading products.txt.\n";

    return products;
}

// Safer save: write a complete temporary file before replacing the old file.
bool saveProducts(const vector<Product>& products) {
    const string tempFile = PRODUCT_FILE + ".tmp";
    const string backupFile = PRODUCT_FILE + ".bak";

    {
        ofstream file(tempFile, ios::trunc);
        if (!file)
            return false;

        file << setprecision(17);
        for (const auto& p : products) {
            file << p.id << " "
                 << quoted(p.name) << " "
                 << p.price << " "
                 << p.stock << " "
                 << p.discount << "\n";
        }

        file.flush();
        if (!file.good())
            return false;
    }

    // Keep a backup until the replacement is confirmed.
    std::remove(backupFile.c_str());

    bool hadOriginal = (std::rename(PRODUCT_FILE.c_str(),
                                    backupFile.c_str()) == 0);

    if (!hadOriginal) {
        // If the original file does not exist yet, that is okay.
        ifstream checkOriginal(PRODUCT_FILE);
        if (checkOriginal.good()) {
            std::remove(tempFile.c_str());
            return false;
        }
    }

    if (std::rename(tempFile.c_str(), PRODUCT_FILE.c_str()) != 0) {
        if (hadOriginal)
            std::rename(backupFile.c_str(), PRODUCT_FILE.c_str());
        std::remove(tempFile.c_str());
        return false;
    }

    if (hadOriginal)
        std::remove(backupFile.c_str());

    return true;
}

// ================= PRODUCT FUNCTIONS =================

void displayProducts() {
    vector<Product> products = loadProducts();

    cout << "\n";
    line();
    cout << "                    PRODUCT INVENTORY\n";
    line();

    cout << left
         << setw(8) << "ID"
         << setw(20) << "PRODUCT"
         << setw(12) << "PRICE"
         << setw(10) << "STOCK"
         << "DISCOUNT\n";

    line();

    for (const auto& p : products) {
        cout << left
             << setw(8) << p.id
             << setw(20) << p.name.substr(0, 19)
             << setw(12) << fixed << setprecision(2) << p.price
             << setw(10) << p.stock
             << p.discount << "%\n";
    }

    if (products.empty())
        cout << "No products available.\n";

    line();
}

void addProduct() {
    vector<Product> products = loadProducts();

    cout << "\n--- ADD NEW PRODUCT ---\n";

    Product p;
    p.id = readInt("Product ID: ");

    for (const auto& item : products) {
        if (item.id == p.id) {
            cout << "Product ID already exists!\n";
            return;
        }
    }

    p.name = readText("Product name: ");
    p.price = readDouble("Price: Rs. ");
    p.stock = readInt("Stock quantity: ");
    p.discount = readDouble("Discount (%): ");

    if (!isfinite(p.price) || p.price < 0 || p.price > 1000000000.0 ||
        p.stock < 0 || !isfinite(p.discount) ||
        p.discount < 0 || p.discount > 100) {
        cout << "Invalid product details!\n";
        return;
    }

    products.push_back(p);

    if (saveProducts(products))
        cout << "\nProduct added successfully!\n";
    else
        cout << "\nError saving product!\n";
}

void searchProduct() {
    int id = readInt("\nEnter Product ID: ");
    vector<Product> products = loadProducts();

    for (const auto& p : products) {
        if (p.id == id) {
            cout << "\nProduct Found!\n";
            line();
            cout << "ID       : " << p.id << "\n";
            cout << "Name     : " << p.name << "\n";
            cout << "Price    : Rs. " << p.price << "\n";
            cout << "Stock    : " << p.stock << "\n";
            cout << "Discount : " << p.discount << "%\n";
            line();
            return;
        }
    }

    cout << "Product not found!\n";
}

void modifyProduct() {
    vector<Product> products = loadProducts();

    int id = readInt("\nEnter Product ID to modify: ");

    for (auto& p : products) {
        if (p.id == id) {
            cout << "\nCurrent product: " << p.name << "\n";

            string name = readText("New name: ");
            double price = readDouble("New price: Rs. ");
            int stock = readInt("New stock: ");
            double discount = readDouble("New discount (%): ");

            if (!isfinite(price) || price < 0 || price > 1000000000.0 ||
                stock < 0 || !isfinite(discount) ||
                discount < 0 || discount > 100) {
                cout << "Invalid details. No changes saved.\n";
                return;
            }

            p.name = name;
            p.price = price;
            p.stock = stock;
            p.discount = discount;

            if (saveProducts(products))
                cout << "Product updated successfully!\n";
            else
                cout << "Error saving changes!\n";

            return;
        }
    }

    cout << "Product not found!\n";
}

void deleteProduct() {
    vector<Product> products = loadProducts();

    int id = readInt("\nEnter Product ID to delete: ");

    for (auto it = products.begin(); it != products.end(); ++it) {
        if (it->id == id) {
            cout << "Deleting: " << it->name << "\n";

            products.erase(it);

            if (saveProducts(products))
                cout << "Product deleted successfully!\n";
            else
                cout << "Error saving changes!\n";

            return;
        }
    }

    cout << "Product not found!\n";
}

// ================= CUSTOMER BILLING =================

void placeOrder() {
    vector<Product> products = loadProducts();
    vector<CartItem> cart;

    if (products.empty()) {
        cout << "\nNo products available. Contact administrator.\n";
        return;
    }

    cout << "\n                 AVAILABLE PRODUCTS\n";
    displayProducts();

    cout << "\nEnter product ID (0 to finish shopping).\n";

    while (true) {
        int id = readInt("\nProduct ID: ");

        if (id == 0)
            break;

        int index = -1;

        for (int i = 0; i < (int)products.size(); i++) {
            if (products[i].id == id) {
                index = i;
                break;
            }
        }

        if (index == -1) {
            cout << "Product not found!\n";
            continue;
        }

        int quantity = readInt("Quantity: ");

        if (quantity <= 0) {
            cout << "Quantity must be positive!\n";
            continue;
        }

        long long alreadyInCart = 0;

        for (const auto& item : cart) {
            if (item.product.id == id)
                alreadyInCart += item.quantity;
        }

        if (alreadyInCart + quantity > products[index].stock) {
            cout << "Insufficient stock! Available: "
                 << products[index].stock - alreadyInCart << "\n";
            continue;
        }

        bool exists = false;

        for (auto& item : cart) {
            if (item.product.id == id) {
                item.quantity += quantity;
                exists = true;
                break;
            }
        }

        if (!exists) {
            cart.push_back({products[index], quantity});
        }

        cout << "Added to cart successfully!\n";
    }

    if (cart.empty()) {
        cout << "\nNo products purchased.\n";
        return;
    }

    double subtotal = 0;
    double totalDiscount = 0;

    cout << "\n\n";
    line();
    cout << "                  SUPERMARKET INVOICE\n";
    line();

    cout << "Date: " << currentDateTime() << "\n\n";

    cout << left
         << setw(18) << "Product"
         << setw(8) << "Qty"
         << setw(12) << "Price"
         << setw(12) << "Amount"
         << "Discount\n";

    line();

    for (const auto& item : cart) {
        double amount = item.product.price * item.quantity;
        double discount = amount * item.product.discount / 100;

        subtotal += amount;
        totalDiscount += discount;

        cout << left
             << setw(18) << item.product.name.substr(0, 17)
             << setw(8) << item.quantity
             << setw(12) << fixed << setprecision(2)
             << item.product.price
             << setw(12) << amount
             << discount << "\n";
    }

    double taxableAmount = subtotal - totalDiscount;
    double tax = taxableAmount * TAX_RATE / 100;
    double grandTotal = taxableAmount + tax;

    if (!isfinite(subtotal) || !isfinite(totalDiscount) ||
        !isfinite(tax) || !isfinite(grandTotal) || grandTotal < 0) {
        cout << "ERROR: Billing total is outside the supported range.\n";
        return;
    }

    line();

    cout << fixed << setprecision(2);
    cout << "Subtotal       : Rs. " << subtotal << "\n";
    cout << "Discount       : Rs. " << totalDiscount << "\n";
    cout << "Tax (5%)       : Rs. " << tax << "\n";

    line();
    cout << "GRAND TOTAL    : Rs. " << grandTotal << "\n";
    line();

    // Update inventory
    for (const auto& item : cart) {
        for (auto& p : products) {
            if (p.id == item.product.id) {
                p.stock -= item.quantity;
                break;
            }
        }
    }

    if (!saveProducts(products)) {
        cout << "ERROR: Could not update inventory. Sale not recorded.\n";
        return;
    }

    // Save sales record
    ofstream sales(SALES_FILE, ios::app);
    ofstream invoice(INVOICE_FILE, ios::app);

    if (!sales || !invoice) {
        cout << "Warning: Could not save sales records.\n";
        return;
    }

    string date = currentDateTime();

    sales << quoted(date) << " " << grandTotal << "\n";

    invoice << "\nInvoice Date: " << date << "\n";

    for (const auto& item : cart) {
        invoice << item.product.name
                << " | Quantity: " << item.quantity
                << " | Price: " << item.product.price << "\n";
    }

    invoice << "Grand Total: Rs. " << grandTotal << "\n";
    invoice << "----------------------------------------\n";

    cout << "\nThank you for shopping with us!\n";
    cout << "Invoice saved successfully.\n";
}

// ================= SALES REPORT =================

void salesReport() {
    ifstream file(SALES_FILE);

    if (!file.is_open()) {
        cout << "Sales file is not available yet.\\n";
        return;
    }

    string date;
    double amount;
    double total = 0;
    int count = 0;

    while (file >> quoted(date) >> amount) {
        total += amount;
        count++;
    }

    cout << "\n";
    line();
    cout << "                    SALES REPORT\n";
    line();

    cout << "Total transactions : " << count << "\n";
    cout << fixed << setprecision(2);
    cout << "Total revenue      : Rs. " << total << "\n";

    if (count > 0)
        cout << "Average bill       : Rs. " << total / count << "\n";

    line();
}

// ================= ADMIN MENU =================

void adminMenu() {
    cout << "\n--- ADMIN LOGIN ---\n";

    if (adminLocked || failedAdminAttempts >= MAX_ADMIN_ATTEMPTS) {
        adminLocked = true;
        cout << "Admin login is locked for this program session.\n";
        return;
    }

    const char* configuredPassword = std::getenv("SUPERMARKET_ADMIN_PASSWORD");

    if (configuredPassword == nullptr || string(configuredPassword).empty()) {
        cout << "Admin password is not configured.\n";
        cout << "Set the SUPERMARKET_ADMIN_PASSWORD environment variable, "
             << "then restart the terminal.\n";
        return;
    }

    string password = readText("Enter password: ");

    if (password != configuredPassword) {
        ++failedAdminAttempts;
        cout << "Incorrect password. Remaining attempts: "
             << (MAX_ADMIN_ATTEMPTS - failedAdminAttempts) << "\n";

        if (failedAdminAttempts >= MAX_ADMIN_ATTEMPTS) {
            adminLocked = true;
            cout << "Maximum failed attempts reached. "
                 << "Admin login is locked until the program restarts.\n";
        }
        return;
    }

    // Reset the counter after a successful login.
    failedAdminAttempts = 0;
    cout << "\nLogin successful!\n";

    while (true) {
        cout << "\n";
        line();
        cout << "                ADMINISTRATION PANEL\n";
        line();

        cout << "1. Add Product\n";
        cout << "2. Display Products\n";
        cout << "3. Search Product\n";
        cout << "4. Modify Product\n";
        cout << "5. Delete Product\n";
        cout << "6. Sales Report\n";
        cout << "7. Back to Main Menu\n";

        int choice = readInt("\nEnter choice: ");

        switch (choice) {
            case 1: addProduct(); break;
            case 2: displayProducts(); break;
            case 3: searchProduct(); break;
            case 4: modifyProduct(); break;
            case 5: deleteProduct(); break;
            case 6: salesReport(); break;
            case 7: return;
            default: cout << "Invalid choice!\n";
        }

        pauseScreen();
    }
}

// ================= MAIN FUNCTION =================

int main() {
    while (true) {
        cout << "\n\n";
        line();
        cout << "           WELCOME TO SUPERMARKET BILLING SYSTEM\n";
        line();

        cout << "1. Customer Billing\n";
        cout << "2. Administrator Login\n";
        cout << "3. Exit\n";

        int choice = readInt("\nEnter your choice: ");

        switch (choice) {
            case 1:
                placeOrder();
                pauseScreen();
                break;

            case 2:
                adminMenu();
                break;

            case 3:
                cout << "\nThank you! Visit Again.\n";
                return 0;

            default:
                cout << "Invalid choice. Try again.\n";
        }
    }
}