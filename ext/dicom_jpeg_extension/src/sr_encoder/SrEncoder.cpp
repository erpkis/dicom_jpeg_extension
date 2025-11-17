#include "sr_encoder.h"
#include <dcmtk/dcmsr/dsrdoc.h>
#include <stdexcept>


std::vector<uint8_t> SrEncoder::dicom_to_sr(DcmDataset *dataset){
    if(dataset == nullptr){
        throw std::runtime_error("Brak datasetu aby przekonwertowac structure report.");
    }

    DSRDocument doc;

    OFCondition status = doc.read(*dataset);

    if(status.bad()){
        throw std::runtime_error("Nie mozna odczytac Structure Reporta.");
    }

    std::ostringstream html;
    html << "<!DOCTYPE html>\n";
    html << "<html>\n";
    html << "<head>\n";
    html << "  <meta charset='UTF-8'>\n";
    html << "  <meta name='viewport' content='width=device-width, initial-scale=1.0'>\n";
    html << "  <title>Structured Report</title>\n";
    html << "  <style>\n";
    html << "    body { font-family: Arial, sans-serif; margin: 20px; line-height: 1.6; }\n";
    html << "    h1 { color: #2c3e50; border-bottom: 2px solid #3498db; }\n";
    html << "    h2 { color: #34495e; margin-top: 20px; }\n";
    html << "    .container { max-width: 800px; margin: 0 auto; }\n";
    html << "    .measurement { background: #ecf0f1; padding: 10px; margin: 10px 0; border-radius: 5px; }\n";
    html << "    table { border-collapse: collapse; width: 100%; margin: 10px 0; }\n";
    html << "    th, td { border: 1px solid #bdc3c7; padding: 8px; text-align: left; }\n";
    html << "    th { background-color: #3498db; color: white; }\n";
    html << "  </style>\n";
    html << "</head>\n";
    html << "<body>\n";
    html << "  <div class='container'>\n";
    html << "    <h1>Raport Strukturalny DICOM</h1>\n";

    doc.renderHTML(html, DSRTypes::HF_renderFullData);
    html << "  </div>\n";
    html << "</body>\n";
    html << "</html>\n";

    std::string html_str = html.str();
 
    
    return std::vector<uint8_t>(html_str.begin(), html_str.end());
}