#pragma once

#include <string>
#include <vector>


struct ConfigurationItem
{
    int id = 0;
    std::string name;
    std::string ci_type = "Server";
    std::string ip_address;
    int port = 0;
    std::string status = "ACTIVE";
};

struct Dependency { // направленная связь между серверами (стрелка)
    int id = 0;
    int source_id = 0; // id источника
    int target_id = 0; // id цели
    std::string protocol = "TCP";
    bool is_critical = true;
};

struct ImpactedNode { // строка отчёта при расчёте зоны риска
    ConfigurationItem item; // пострадавший узел
    bool is_critical_impact; //  приведёт ли авария к полному отказу этого сервера
    int distance;  // глубина каскада (1 — прямой сосед упавшего сервера, 2 — пострадал по цепочке через один узел)  
};

struct SpofResult { // cтрока отчёта для поиска единых точек отказа
    ConfigurationItem item; // сервер
    int total_affected;  // cколько серверов это заденет
    int critical_affected; // сколько ляжет
};