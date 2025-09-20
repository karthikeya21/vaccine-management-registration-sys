A C++ and sql based application to manage COVID-19 vaccination centers, vaccine stock, and patient vaccination records. The system supports both **Admin** and **User** roles, providing functionalities such as adding centers, managing vaccine stock, booking vaccination appointments, and generating receipts.
## Features

### Admin
- Add new vaccination centers.
- Update vaccine stock for centers.
- Display vaccine stock for all centers.
- View all patient vaccination data.
- Search for patients by name or username.
- Secure login authentication.

### User
- Apply for vaccination doses (first or second dose).
- View available slots and choose vaccination center and date.
- Print vaccination appointment receipts.
- Secure login authentication.

## Technologies Used
- **C++**: Core programming language.
- **MySQL**: Database to store users, centers, slots, and vaccination records.
- **MySQL Connector/C++**: To connect C++ with MySQL database.
- **File I/O**: Generate receipt text files for appointments.

### sample sql data for insertion
  -- Create an admin account
INSERT INTO users (name, username, password, role)
VALUES ('System Admin','admin','admin123','admin');

-- Add a sample center
INSERT INTO vaccine_stock (center_name, available_doses)
VALUES ('City Health Center', 100);

-- Add a slot for tomorrow
INSERT INTO slots (center_id, slot_date, available_slots)
VALUES (1, CURDATE() + INTERVAL 1 DAY, 50);
