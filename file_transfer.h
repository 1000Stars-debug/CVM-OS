#ifndef FILE_TRANSFER_H
#define FILE_TRANSFER_H

#include <WiFi.h>
#include <WebServer.h>
#include <SD.h>

namespace NetworkTransfer {

    inline WebServer server(80);
    inline File uploadFile;
    inline bool is_running = false;

    inline String getFileListHTML() {
        String html = "<h3>[ SD CARD FILES ]</h3><table style='margin:auto; text-align:left; border-spacing: 15px 5px;'>";
        File root = SD.open("/");
        if (!root) return "<p style='color:red'>SD CARD ERROR</p>";
        
        int count = 0;
        while (File file = root.openNextFile()) {
            if (!file.isDirectory()) {
                String fileName = String(file.name());
                if (fileName.startsWith("/")) fileName = fileName.substring(1); 
                
                html += "<tr>";
                html += "<td>" + fileName + "</td>";
                html += "<td>" + String(file.size() / 1024.0, 1) + " KB</td>";
                html += "<td><a href='/delete?name=/" + fileName + "' style='color:#f00; text-decoration:none;' onclick=\"return confirm('Delete " + fileName + "?')\">[DELETE]</a></td>";
                html += "</tr>";
                count++;
            }
            file.close();
        }
        if(count == 0) html += "<tr><td colspan='3'>No files found</td></tr>";
        html += "</table>";
        root.close();
        return html;
    }

    inline String getIndexHTML() {
        String ipAddr = WiFi.localIP().toString();
        String html = R"=====(
        <!DOCTYPE html>
        <html>
        <head>
          <title>CVM OS File Manager</title>
          <style>
            body { font-family: monospace; background: #111; color: #0f0; text-align: center; padding: 20px; }
            .box { border: 2px solid #0f0; padding: 20px; display: inline-block; border-radius: 10px; background: #000; min-width: 350px;}
            input[type=file] { padding: 10px; color: #fff; }
            input[type=submit] { padding: 10px 20px; background: #0f0; color: #000; border: none; cursor: pointer; font-weight: bold; margin-top:10px;}
            hr { border: 1px solid #333; margin: 20px 0; }
          </style>
        </head>
        <body>
          <div class="box">
              <h2>[ CVM OS File Manager ]</h2>
              <form method='POST' action='/upload' enctype='multipart/form-data'>
                <input type='file' name='f' required><br>
                <input type='submit' value='TRANSMIT TO CONSOLE'>
              </form>
              <hr>
        )=====";
        html += getFileListHTML();
        html += "</div></body></html>";
        return html;
    }

    inline void handleUpload() {
        HTTPUpload& upload = server.upload();
        if (upload.status == UPLOAD_FILE_START) {
            String filename = upload.filename;
            if (!filename.startsWith("/")) filename = "/" + filename;
            if (SD.exists(filename)) SD.remove(filename);
            uploadFile = SD.open(filename, FILE_WRITE);
        } else if (upload.status == UPLOAD_FILE_WRITE) {
            if (uploadFile) uploadFile.write(upload.buf, upload.currentSize);
        } else if (upload.status == UPLOAD_FILE_END) {
            if (uploadFile) uploadFile.close();
        }
    }

    inline void start(const char* ssid, const char* password) {
        if (is_running) return;
        WiFi.begin(ssid, password);
        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 20) {
            delay(500);
            attempts++;
        }
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("[OS] WiFi Connection Failed");
            return;
        }

        Serial.print("[OS] Connected! Connect to: http://");
        Serial.println(WiFi.localIP());

        server.on("/", HTTP_GET, []() { server.send(200, "text/html", getIndexHTML()); });
        server.on("/upload", HTTP_POST, []() {
            server.sendHeader("Location", "/");
            server.send(303);
        }, handleUpload);
        server.on("/delete", HTTP_GET, []() {
            String path = server.arg("name");
            if (SD.exists(path)) SD.remove(path);
            server.sendHeader("Location", "/");
            server.send(303);
        });
        server.begin();
        is_running = true;
    }

    inline void handle() { if (is_running) server.handleClient(); }

    inline void stop() {
        if (is_running) {
            server.stop();
            WiFi.disconnect(true);
            WiFi.mode(WIFI_OFF);
            is_running = false;
            Serial.println("[OS] WiFi Offline.");
        }
    }
}
#endif