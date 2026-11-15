#ifndef USER_H
#define USER_H

#include <string>

class User {
protected:
    int id;
    std::string username;
    std::string password;
    std::string role;

public:
    // Constructor
    User(int id, std::string uname, std::string pass, std::string r) 
        : id(id), username(uname), password(pass), role(r) {}
    
    virtual ~User() {} // Virtual destructor buat keamanan polimorfisme

    // Encapsulation: Getter & Setter
    std::string getUsername() const { return username; }
    std::string getRole() const { return role; }
    int getId() const { return id; }
    std::string getPassword() const { return password; }

    // Pure Virtual Function (Abstraksi & Polimorfisme)
    virtual void showMenu() = 0; 
};

#endif