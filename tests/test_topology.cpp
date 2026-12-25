#include "TopologyGraph.hpp"
#include "GraphVisualizer.hpp"
#include <cassert>
#include <iostream>

int main() {
    TopologyGraph g;

    assert(g.getAllItems().empty());
    assert(g.getIsolatedItems().empty());
    assert(g.analyzeImpact(1).empty());
    assert(g.findSinglePointsOfFailure().empty());
    assert(!g.getItemByIp("10.0.0.1").has_value());

    g.addItem({1, "Gateway", "Server", "10.0.0.1", 443, "ACTIVE"});
    g.addItem({2, "Frontend", "Server", "10.0.0.2", 80, "ACTIVE"});
    g.addItem({3, "Backend", "Server", "10.0.0.3", 8080, "ACTIVE"});
    g.addItem({4, "DB", "Server", "10.0.0.4", 5432, "ACTIVE"});
    g.addItem({5, "Redis", "Server", "10.0.0.5", 6379, "ACTIVE"});
    g.addItem({6, "Backup", "Server", "10.0.0.6", 22, "ACTIVE"});

    auto srv = g.getItemByIp("10.0.0.4");
    assert(srv.has_value() && srv->name == "DB");
    assert(g.getItemById(1)->ip_address == "10.0.0.1");

    assert(!g.getItemById(999).has_value());
    assert(!g.getItemByIp("999.999.999.999").has_value());
    assert(!g.updateItemStatus(999, "DOWN"));
    assert(!g.updateItemIp(999, "10.0.0.99"));
    assert(!g.removeItem(999));

    g.addDependency({1, 1, 2, "HTTPS", true});
    g.addDependency({2, 2, 3, "HTTP", true});
    g.addDependency({3, 3, 4, "TCP:5432", true});
    g.addDependency({4, 3, 5, "TCP:6379", false});

    assert(g.getOutboundDependencies(3).size() == 2);
    assert(g.getInboundDependencies(4).size() == 1);
    auto lonely = g.getIsolatedItems();
    assert(lonely.size() == 1 && lonely[0].name == "Backup");

    auto impact = g.analyzeImpact(4);
    assert(impact.size() == 3);
    assert(impact[0].item.name == "Backend" && impact[0].distance == 1 && impact[0].is_critical_impact);
    assert(impact[1].item.name == "Frontend" && impact[1].distance == 2 && impact[1].is_critical_impact);
    assert(impact[2].item.name == "Gateway" && impact[2].distance == 3 && impact[2].is_critical_impact);

    auto cache_impact = g.analyzeImpact(5);
    assert(cache_impact.size() == 3);
    assert(cache_impact[0].is_critical_impact == false);

    auto spof = g.findSinglePointsOfFailure();
    assert(!spof.empty());
    assert(spof[0].item.name == "DB" && spof[0].critical_affected == 3);

    g.addDependency({5, 4, 3, "SYNC", true});
    auto cycle_res = g.analyzeImpact(4);
    assert(cycle_res.size() == 3);

    assert(g.updateItemStatus(6, "DOWN"));
    assert(g.getItemById(6)->status == "DOWN");
    assert(g.updateItemIp(6, "10.0.0.66"));
    assert(!g.getItemByIp("10.0.0.6").has_value());
    assert(g.getItemByIp("10.0.0.66").has_value());

    assert(GraphVisualizer::renderToPng(g, "test_out.png", 4));

    assert(g.removeDependency(3, 5));
    assert(!g.removeDependency(3, 5));
    assert(g.removeItem(2));
    assert(g.getOutboundDependencies(1).empty());

    g.clear();
    assert(g.getAllItems().empty());

    std::cout << "All tests passed!\n";
    return 0;
}
