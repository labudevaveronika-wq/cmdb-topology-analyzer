#include "GraphVisualizer.hpp"
#include <fstream>
#include <cstdlib>
#include <unordered_set>

bool GraphVisualizer::renderToPng(const TopologyGraph& graph,
                                  const std::string& output_png,
                                  int failed_id) {
    const std::string dot_file = "topology.dot";
    std::ofstream out(dot_file);
    if (!out.is_open()) {
        return false;
    }

    // Определяем узлы из зоны риска, если задан упавший сервер
    std::unordered_set<int> impacted_ids;
    std::string chart_title = "Карта топологии сетевых зависимостей (CMDB)";

    if (failed_id != -1) {
        auto failed_item = graph.getItemById(failed_id);
        if (failed_item.has_value()) {
            chart_title = "Анализ зоны риска при отказе: " + failed_item->name +
                          " (" + failed_item->ip_address + ")";
        }
        std::vector<ImpactedNode> impacted = graph.analyzeImpact(failed_id);
        for (size_t i = 0; i < impacted.size(); ++i) {
            impacted_ids.insert(impacted[i].item.id);
        }
    }

    // Общие настройки холста Graphviz (высокое разрешение DPI=150, сглаженные линии)
    out << "digraph CMDBTopology {\n";
    out << "  graph [rankdir=LR, dpi=150, splines=true, nodesep=0.6, ranksep=1.1, "
        << "fontname=\"DejaVu Sans\", bgcolor=\"#f8f9fa\", pad=\"0.4\"];\n";
    out << "  node [shape=plain, fontname=\"DejaVu Sans\"];\n";
    out << "  edge [fontname=\"DejaVu Sans\", fontsize=9, penwidth=1.6];\n\n";

    // Заголовок схемы сверху
    out << "  labelloc=\"t\";\n";
    out << "  label=<<FONT POINT-SIZE=\"14\"><B>" << chart_title << "</B></FONT><BR/><BR/>>;\n\n";

    // 1. Отрисовка серверов в виде аккуратных HTML-карточек
    std::vector<ConfigurationItem> items = graph.getAllItems();
    for (size_t i = 0; i < items.size(); ++i) {
        const ConfigurationItem& item = items[i];

        std::string header_bg = "#198754"; // Изумрудный (ACTIVE)
        std::string body_bg   = "#ffffff";
        std::string border_col = "#198754";
        std::string state_badge = "ACTIVE";

        bool no_in  = graph.getInboundDependencies(item.id).empty();
        bool no_out = graph.getOutboundDependencies(item.id).empty();

        if (item.id == failed_id || item.status == "DOWN") {
            header_bg   = "#dc3545"; // Красный (Отказ)
            body_bg     = "#fff5f5";
            border_col  = "#dc3545";
            state_badge = "DOWN (ОТКАЗ)";
        } else if (impacted_ids.find(item.id) != impacted_ids.end()) {
            header_bg   = "#fd7e14"; // Янтарно-оранжевый (Зона риска)
            body_bg     = "#fff9db";
            border_col  = "#fd7e14";
            state_badge = "В ЗОНЕ РИСКА";
        } else if (no_in && no_out) {
            header_bg   = "#6c757d"; // Серый (Изолированный)
            body_bg     = "#f1f3f5";
            border_col  = "#adb5bd";
            state_badge = "ИЗОЛИРОВАН";
        }

        out << "  node_" << item.id << " [label=<\n"
            << "    <TABLE BORDER=\"1\" CELLBORDER=\"0\" CELLSPACING=\"0\" CELLPADDING=\"6\" "
            << "COLOR=\"" << border_col << "\" BGCOLOR=\"" << body_bg << "\">\n"
            << "      <TR><TD BGCOLOR=\"" << header_bg << "\" ALIGN=\"CENTER\">"
            << "<FONT COLOR=\"white\"><B>" << item.name << "</B></FONT></TD></TR>\n"
            << "      <TR><TD ALIGN=\"LEFT\"><FONT POINT-SIZE=\"9\" COLOR=\"#495057\">"
            << "IP: <B>" << item.ip_address << "</B> : " << item.port << "</FONT></TD></TR>\n"
            << "      <TR><TD ALIGN=\"LEFT\"><FONT POINT-SIZE=\"8\" COLOR=\"" << header_bg << "\">"
            << "● " << state_badge << "</FONT></TD></TR>\n"
            << "    </TABLE>\n"
            << "  >];\n";
    }

    out << "\n";

    // 2. Отрисовка связей (стрелок)
    for (size_t i = 0; i < items.size(); ++i) {
        std::vector<Dependency> deps = graph.getOutboundDependencies(items[i].id);
        for (size_t j = 0; j < deps.size(); ++j) {
            std::string color = deps[j].is_critical ? "#c92a2a" : "#868e96";
            std::string style = deps[j].is_critical ? "solid" : "dashed";
            std::string label_text = deps[j].protocol + (deps[j].is_critical ? " [CRIT]" : " [OPT]");

            out << "  node_" << deps[j].source_id << " -> node_" << deps[j].target_id
                << " [label=<<TABLE BORDER=\"0\" CELLBORDER=\"0\" BGCOLOR=\"#f8f9fa\"><TR><TD>"
                << "<FONT COLOR=\"" << color << "\">" << label_text << "</FONT>"
                << "</TD></TR></TABLE>>, "
                << "color=\"" << color << "\", style=\"" << style << "\"];\n";
        }
    }

    // 3. Легенда внизу схемы
    out << "\n  subgraph cluster_legend {\n";
    out << "    label=\"Легенда схемы\"; fontsize=10; color=\"#dee2e6\"; style=\"rounded\";\n";
    out << "    leg [shape=plain, label=<\n";
    out << "      <TABLE BORDER=\"0\" CELLBORDER=\"0\" CELLSPACING=\"8\">\n";
    out << "        <TR>\n";
    out << "          <TD BGCOLOR=\"#198754\"><FONT COLOR=\"white\" POINT-SIZE=\"8\">  ACTIVE (Штатно)  </FONT></TD>\n";
    out << "          <TD BGCOLOR=\"#dc3545\"><FONT COLOR=\"white\" POINT-SIZE=\"8\">  DOWN (Отказ)  </FONT></TD>\n";
    out << "          <TD BGCOLOR=\"#fd7e14\"><FONT COLOR=\"white\" POINT-SIZE=\"8\">  Зона риска  </FONT></TD>\n";
    out << "          <TD BGCOLOR=\"#6c757d\"><FONT COLOR=\"white\" POINT-SIZE=\"8\">  Изолирован  </FONT></TD>\n";
    out << "        </TR>\n";
    out << "      </TABLE>\n";
    out << "    >];\n";
    out << "  }\n";

    out << "}\n";
    out.close();

    std::string cmd = "dot -Tpng " + dot_file + " -o " + output_png;
    int result = std::system(cmd.c_str());
    return result == 0;
}
