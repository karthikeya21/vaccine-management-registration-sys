#include <iostream>
#include <stdexcept>
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/statement.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/exception.h>
#include <iomanip>
#include <string>
#include <ctime>
#include <memory>
#include <fstream>

using namespace std;
using namespace sql;

// MySQL connection details
const string HOST = "tcp://127.0.0.1:3306";  // Modify host and port if needed
const string USER = "your_mysql_user";
const string PASSWORD = "your_mysql_password";
const string DB = "covid_management";

// Helper function to calculate the next available dates for slots
string getNextDate(int daysAhead) {
    time_t t = time(0) + (daysAhead * 86400);  // Add days in seconds
    tm* now = localtime(&t);
    char dateStr[11];
    strftime(dateStr, sizeof(dateStr), "%Y-%m-%d", now);  // Format: YYYY-MM-DD
    return string(dateStr);
}

// Helper function to determine time slot based on available slots
string getTimeSlot(int available_slots) {
    if (available_slots > 90) return "08:00-09:00";
    else if (available_slots > 80) return "09:00-10:00";
    else if (available_slots > 70) return "10:00-11:00";
    else if (available_slots > 60) return "11:00-12:00";
    else if (available_slots > 50) return "12:00-13:00";
    else if (available_slots > 40) return "13:00-14:00";
    else if (available_slots > 30) return "14:00-15:00";
    else if (available_slots > 20) return "15:00-16:00";
    else if (available_slots > 10) return "16:00-17:00";
    else return "17:00-18:00";
}

// Abstract Base Class for Person
class Person {
protected:
    string name;
    string username;
    string password;
public:
    virtual void displayMenu() = 0;
    virtual void login() = 0;
};

// Derived Class for Admin
class Admin : public Person {
public:
    void displayMenu() override {
        cout << "\n1. Add Center\n2. Add Vaccine Stock\n3. Display Vaccine Stock\n4. Show Patient Data\n5. Search Patient\n6. Logout\n";
    }

    void login() override {
        cout << "\n-- Admin Login --\n";
        if (authenticate("admin")) {
            cout << "Login successful!\n";
            displayMenu();
            int choice;
            cout << "Enter choice: ";
            cin >> choice;
            switch (choice) {
                case 1: addCenter(); break;
                case 2: addVaccineStock(); break;
                case 3: displayVaccineStock(); break;
                case 4: showPatientData(); break;
                case 5: searchPatient(); break;
                case 6: cout << "Logging out...\n"; return;
                default: cout << "Invalid choice!\n"; break;
            }
        } else {
            cout << "Admin login failed.\n";
        }
    }

    void addCenter() {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        string center_name;
        int initial_stock;

        cout << "Enter new center name: ";
        cin.ignore();
        getline(cin, center_name);
        cout << "Enter initial stock of vaccines for the center: ";
        cin >> initial_stock;

        unique_ptr<PreparedStatement> pstmt(conn->prepareStatement("INSERT INTO vaccine_stock (center_name, available_doses) VALUES (?, ?)"));
        pstmt->setString(1, center_name);
        pstmt->setInt(2, initial_stock);

        try {
            pstmt->execute();
            cout << "New center '" << center_name << "' added successfully with " << initial_stock << " doses.\n";
        } catch (sql::SQLException& e) {
            cout << "Failed to add new center. Error: " << e.what() << endl;
        }
    }

    void addVaccineStock() {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        string center_name;
        int doses;

        cout << "Enter center name: ";
        cin.ignore();
        getline(cin, center_name);
        cout << "Enter number of doses to add: ";
        cin >> doses;

        unique_ptr<PreparedStatement> pstmt(conn->prepareStatement("UPDATE vaccine_stock SET available_doses = available_doses + ? WHERE center_name = ?"));
        pstmt->setInt(1, doses);
        pstmt->setString(2, center_name);

        try {
            pstmt->execute();
            cout << "Vaccine stock updated successfully for " << center_name << ".\n";
        } catch (sql::SQLException& e) {
            cout << "Failed to update stock. Error: " << e.what() << endl;
        }
    }

    void displayVaccineStock() {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        unique_ptr<Statement> stmt(conn->createStatement());
        unique_ptr<ResultSet> res(stmt->executeQuery("SELECT * FROM vaccine_stock"));

        cout << "Center ID | Center Name       | Available Doses\n";
        cout << "---------------------------------------------\n";
        while (res->next()) {
            cout << res->getInt("center_id") << "         | " << res->getString("center_name") << "             | " << res->getInt("available_doses") << endl;
        }
    }

    void showPatientData() {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        unique_ptr<Statement> stmt(conn->createStatement());
        unique_ptr<ResultSet> res(stmt->executeQuery(
            "SELECT users.name, vaccination_records.dose_number, vaccination_records.vaccination_date, "
            "vaccination_records.time_slot, vaccine_stock.center_name "
            "FROM vaccination_records "
            "JOIN users ON vaccination_records.user_id = users.id "
            "JOIN vaccine_stock ON vaccination_records.center_id = vaccine_stock.center_id"));

        cout << "Name       | Dose Number | Date       | Time Slot  | Center Name\n";
        cout << "--------------------------------------------------------------\n";
        while (res->next()) {
            cout << res->getString("name") << "       | " << res->getInt("dose_number") << "          | "
                 << res->getString("vaccination_date") << "   | " << res->getString("time_slot") << " | "
                 << res->getString("center_name") << endl;
        }
    }

    void searchPatient() {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        string patient_name;
        cout << "Enter patient name or username to search: ";
        cin.ignore();
        getline(cin, patient_name);

        unique_ptr<PreparedStatement> pstmt(conn->prepareStatement(
            "SELECT users.name, vaccination_records.dose_number, vaccination_records.vaccination_date, "
            "vaccination_records.time_slot, vaccine_stock.center_name "
            "FROM vaccination_records "
            "JOIN users ON vaccination_records.user_id = users.id "
            "JOIN vaccine_stock ON vaccination_records.center_id = vaccine_stock.center_id "
            "WHERE users.name LIKE ? OR users.username LIKE ?"));
        pstmt->setString(1, "%" + patient_name + "%");
        pstmt->setString(2, "%" + patient_name + "%");

        unique_ptr<ResultSet> res(pstmt->executeQuery());

        if (res->rowsCount() > 0) {
            cout << "Name       | Dose Number | Date       | Time Slot  | Center Name\n";
            cout << "--------------------------------------------------------------\n";
            while (res->next()) {
                cout << res->getString("name") << "       | " << res->getInt("dose_number") << "          | "
                     << res->getString("vaccination_date") << "   | " << res->getString("time_slot") << " | "
                     << res->getString("center_name") << endl;
            }
        } else {
            cout << "No records found for '" << patient_name << "'.\n";
        }
    }

private:
    bool authenticate(const string& role) {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        string user, pass;
        cout << "Username: "; cin >> user;
        cout << "Password: "; cin >> pass;

        unique_ptr<PreparedStatement> pstmt(conn->prepareStatement(
            "SELECT * FROM users WHERE username = ? AND password = ? AND role = ?"));
        pstmt->setString(1, user);
        pstmt->setString(2, pass);
        pstmt->setString(3, role);

        unique_ptr<ResultSet> res(pstmt->executeQuery());

        return res->next();  // Returns true if a record is found, else false
    }
};

// Derived Class for User
class User : public Person {
public:
    void displayMenu() override {
        cout << "\n1. Apply for Dose\n2. Print Receipt\n3. Logout\n";
    }

    void login() override {
        cout << "\n-- User Login --\n";
        if (authenticate("user")) {
            cout << "Login successful!\n";
            displayMenu();
            int choice;
            cout << "Enter choice: ";
            cin >> choice;
            switch (choice) {
                case 1: applyForDose(); break;
                case 2: printReceipt(); break;
                case 3: cout << "Logging out...\n"; return;
                default: cout << "Invalid choice!\n"; break;
            }
        } else {
            cout << "User login failed.\n";
        }
    }

    void applyForDose() {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        int dose_number;
        string center_id, selected_date, time_slot;

        cout << "Enter dose number (1 for first dose, 2 for second dose): ";
        cin >> dose_number;

        unique_ptr<Statement> stmt(conn->createStatement());
        unique_ptr<ResultSet> res(stmt->executeQuery(
            "SELECT slots.center_id, vaccine_stock.center_name, slots.slot_date, slots.available_slots "
            "FROM slots JOIN vaccine_stock ON slots.center_id = vaccine_stock.center_id "
            "WHERE slots.available_slots > 0 ORDER BY slots.slot_date"));

        cout << "\nAvailable Centers and Dates:\n";
        cout << "Center ID | Center Name       | Date       | Available Slots\n";
        cout << "------------------------------------------------------------\n";
        while (res->next()) {
            cout << res->getInt("center_id") << "         | " << res->getString("center_name") << " | "
                 << res->getString("slot_date") << " | " << res->getInt("available_slots") << "\n";
        }

        cout << "\nEnter the center ID for your vaccination: ";
        cin >> center_id;
        cout << "Enter the date for your vaccination (YYYY-MM-DD): ";
        cin >> selected_date;

        unique_ptr<PreparedStatement> pstmt(conn->prepareStatement(
            "SELECT available_slots FROM slots WHERE center_id = ? AND slot_date = ? AND available_slots > 0"));
        pstmt->setString(1, center_id);
        pstmt->setString(2, selected_date);

        unique_ptr<ResultSet> slot_res(pstmt->executeQuery());

        if (slot_res->next()) {
            int available_slots = slot_res->getInt("available_slots");

            // Determine time slot based on available slots
            time_slot = getTimeSlot(available_slots);

            pstmt.reset(conn->prepareStatement("UPDATE slots SET available_slots = available_slots - 1 WHERE center_id = ? AND slot_date = ?"));
            pstmt->setString(1, center_id);
            pstmt->setString(2, selected_date);
            pstmt->execute();

            pstmt.reset(conn->prepareStatement(
                "INSERT INTO vaccination_records (user_id, dose_number, vaccination_date, center_id, time_slot) "
                "VALUES ((SELECT id FROM users WHERE username = ?), ?, ?, ?, ?)"));
            pstmt->setString(1, username);
            pstmt->setInt(2, dose_number);
            pstmt->setString(3, selected_date);
            pstmt->setString(4, center_id);
            pstmt->setString(5, time_slot);

            pstmt->execute();
            cout << "Vaccination booked successfully for " << selected_date << " at " << time_slot << " at center ID " << center_id << ".\n";
        } else {
            cout << "No available slots for the selected date and center.\n";
        }
    }

    void printReceipt() {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        // Retrieve the user's latest appointment details
        unique_ptr<PreparedStatement> pstmt(conn->prepareStatement(
            "SELECT vaccination_records.dose_number, vaccination_records.vaccination_date, vaccination_records.time_slot, vaccine_stock.center_name "
            "FROM vaccination_records "
            "JOIN users ON vaccination_records.user_id = users.id "
            "JOIN vaccine_stock ON vaccination_records.center_id = vaccine_stock.center_id "
            "WHERE users.username = ? ORDER BY vaccination_records.vaccination_date DESC LIMIT 1"));
        pstmt->setString(1, username);

        unique_ptr<ResultSet> res(pstmt->executeQuery());

        if (res->next()) {
            // Gather appointment details
            int dose_number = res->getInt("dose_number");
            string vaccination_date = res->getString("vaccination_date");
            string time_slot = res->getString("time_slot");
            string center_name = res->getString("center_name");

            // Create a receipt file with the user's username
            string filename = username + "_appointment_receipt.txt";
            ofstream receipt_file(filename);

            if (receipt_file.is_open()) {
                receipt_file << "COVID-19 Vaccination Appointment Receipt\n";
                receipt_file << "----------------------------------------\n";
                receipt_file << "Username       : " << username << "\n";
                receipt_file << "Dose Number    : " << dose_number << "\n";
                receipt_file << "Date           : " << vaccination_date << "\n";
                receipt_file << "Time Slot      : " << time_slot << "\n";
                receipt_file << "Center Name    : " << center_name << "\n";
                receipt_file << "----------------------------------------\n";
                receipt_file << "Thank you for booking your vaccination appointment.\n";

                receipt_file.close();
                cout << "Receipt saved to " << filename << "\n";
            } else {
                cout << "Error: Could not create receipt file.\n";
            }
        } else {
            cout << "No recent appointment found.\n";
        }
    }
    }

private:
    bool authenticate(const string& role) {
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
        unique_ptr<Connection> conn(driver->connect(HOST, USER, PASSWORD));
        conn->setSchema(DB);

        string user, pass;
        cout << "Username: "; cin >> user;
        cout << "Password: "; cin >> pass;

        unique_ptr<PreparedStatement> pstmt(conn->prepareStatement(
            "SELECT * FROM users WHERE username = ? AND password = ? AND role = ?"));
        pstmt->setString(1, user);
        pstmt->setString(2, pass);
        pstmt->setString(3, role);

        unique_ptr<ResultSet> res(pstmt->executeQuery());

        return res->next();  // Returns true if a record is found, else false
    }
};

// Main Menu for Admin and User
void mainMenu() {
    Admin admin;
    User user;

    int choice;
    cout << "\nWelcome to COVID-19 Management System\n1. Admin Login\n2. User Login\n3. Exit\n";
    cout << "Enter choice: ";
    cin >> choice;

    switch (choice) {
        case 1: admin.login(); break;
        case 2: user.login(); break;
        case 3: exit(0);
        default: cout << "Invalid choice!\n"; break;
    }
}

int main() {
    try {
        mainMenu();
    } catch (const sql::SQLException& e) {
        cerr << "SQL Error: " << e.what() << endl;
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
    }
    return 0;
}

