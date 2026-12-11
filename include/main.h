#include <Arduino.h>

#ifndef __MAIN_H
#define __MAIN_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">

<head>
    <title>ESP32_A1S_Ratio - %HOSTNAME%</title>
    <style>
        :root {
            color-scheme: dark;
            font-family: Arial, Helvetica, sans-serif;
            background: #111315;
            color: #d7d9da;
        }

        * {
            box-sizing: border-box;
        }

        body {
            max-width: 620px;
            margin: 24px auto;
            padding: 0 14px 48px;
            background: radial-gradient(ellipse at top, #303437 0, #17191b 55%, #101112 100%);
        }

        a {
            color: #e4a34a;
            text-decoration: none;
        }

        a:hover {
            color: #ffd17a;
            text-decoration: underline;
        }

        .radio {
            padding: 18px;
            border: 1px solid #55595b;
            border-radius: 12px;
            background: linear-gradient(155deg, #55595b 0%, #303335 18%, #202224 60%, #383b3d 100%);
            box-shadow: 0 16px 35px #000b, inset 0 1px 0 #ffffff35, inset 0 -2px 3px #0009;
        }

        .radio-header {
            display: flex;
            align-items: baseline;
            justify-content: space-between;
            margin: 0 3px 12px;
            color: #b7b9b9;
            font-size: 12px;
            font-weight: bold;
            letter-spacing: 2px;
            text-transform: uppercase;
        }

        .radio-header strong {
            color: #f0a54b;
            font-size: 17px;
            letter-spacing: 3px;
        }

        .display {
            overflow: hidden;
            padding: 12px 14px;
            border: 1px solid #15110b;
            border-radius: 5px;
            background: linear-gradient(180deg, #21190e, #30200c);
            box-shadow: inset 0 2px 9px #000, 0 1px 0 #ffffff20;
            color: #ffb84f;
            text-shadow: 0 0 8px #f58b1f80;
        }

        .lcd {
            overflow: hidden;
            min-height: 38px;
            padding: 0 0 5px;
            font-family: 'LCD', 'Courier New', monospace;
            font-size: clamp(22px, 6vw, 32px);
            white-space: nowrap;
        }

        .smalllcd {
            overflow: hidden;
            min-height: 24px;
            padding: 3px 0 0;
            color: #e7a443;
            font-family: 'LCD', 'Courier New', monospace;
            font-size: 15px;
            white-space: nowrap;
        }

        .volume-section {
            display: grid;
            grid-template-columns: auto 1fr;
            align-items: center;
            gap: 12px;
            margin: 16px 2px 20px;
            color: #bcbfc0;
            font-size: 11px;
            font-weight: bold;
            letter-spacing: 1px;
        }

        .volume-control {
            min-width: 0;
        }

        .volume-bar {
            position: relative;
            width: 100%;
            height: 14px;
            margin: 0 0 9px;
            border: 1px solid #171819;
            border-radius: 2px;
            background: repeating-linear-gradient(90deg, #17191a 0 8px, #343738 8px 10px);
            color: #fff;
            font-weight: bold;
        }

        .volume-bar-fill {
            width: 0;
            height: 100%;
            background: linear-gradient(90deg, #bd6426, #f3b84e);
            box-shadow: 0 0 7px #f5a53a80;
        }

        .sd-usage {
            margin: 8px 2px 12px;
            color: #bcbfc0;
            font-size: 11px;
        }

        .sd-usage-bar {
            width: 100%;
            height: 12px;
            margin-top: 6px;
            border: 1px solid #171819;
            border-radius: 2px;
            background: repeating-linear-gradient(90deg, #17191a 0 8px, #343738 8px 10px);
        }

        .sd-usage-fill {
            width: 0;
            height: 100%;
            background: linear-gradient(90deg, #bd6426, #f3b84e);
            box-shadow: 0 0 7px #f5a53a80;
        }

        .centered {
            position: absolute;
            z-index: 1;
            top: 50%;
            left: 50%;
            transform: translate(-50%, -50%);
            color: #fff0d0;
            font-size: 10px;
            text-shadow: 0 1px 2px #000;
        }

        input[type="range"] {
            display: block;
            width: 100%;
            height: 5px;
            margin: 0;
            accent-color: #e9a23c;
            cursor: pointer;
        }

        .buttonscontainer {
            display: grid;
            grid-template-columns: repeat(5, minmax(0, 1fr));
            gap: 8px;
            margin: 0 0 20px;
        }

        button {
            min-width: 0;
            min-height: 64px;
            padding: 7px 3px;
            border: 1px solid #111;
            border-radius: 5px;
            background: linear-gradient(180deg, #686c6e, #383b3d 48%, #242628 52%, #414446);
            color: #f1f0eb;
            font-size: 23px;
            text-align: center;
            text-shadow: 0 1px 2px #000;
            box-shadow: inset 0 1px 0 #ffffff40, 0 3px 3px #0009;
            cursor: pointer;
        }

        button::after {
            display: block;
            margin-top: 5px;
            color: #e8ad58;
            font-size: 8px;
            font-weight: bold;
            letter-spacing: 1px;
        }

        button:nth-child(1)::after { content: "SEEK"; }
        button:nth-child(2)::after { content: "VOL -"; }
        button:nth-child(3)::after { content: "PLAY"; }
        button:nth-child(4)::after { content: "VOL +"; }
        button:nth-child(5)::after { content: "SEEK"; }

        button:hover {
            border-color: #d38b37;
            background: linear-gradient(180deg, #777b7d, #45484a 48%, #292b2d 52%, #4b4e50);
        }

        button:active {
            transform: translateY(2px);
            box-shadow: inset 0 2px 5px #000b, 0 1px 1px #0009;
        }

        .section-label {
            margin: 18px 2px 8px;
            color: #b7b9b9;
            font-size: 11px;
            font-weight: bold;
            letter-spacing: 2px;
            text-transform: uppercase;
        }

        .singleStationContainer {
            display: flex;
            align-items: center;
            gap: 10px;
            padding: 7px 9px;
            border-bottom: 1px solid #ffffff12;
            color: #e1e2e2;
        }

        .singleStationContainer:nth-child(even) {
            background: #00000018;
        }

        .station {
            overflow: hidden;
            flex: 1;
            margin: 0;
            font-size: 13px;
            text-overflow: ellipsis;
            white-space: nowrap;
            cursor: pointer;
        }

        .station:hover {
            color: #ffd17a;
        }

        .playStationButton {
            display: inline-block;
            padding: 4px 7px;
            border: 1px solid #9a6b30;
            border-radius: 3px;
            background: linear-gradient(#aa7436, #71491f);
            color: #fff2d6;
            cursor: pointer;
        }

        .playStationButton:hover {
            background: #d18d3a;
            color: #17191b;
        }

        .sd-upload {
            margin: 8px 0 12px;
            padding: 14px;
            border: 1px dashed #9a6b30;
            border-radius: 4px;
            color: #bcbfc0;
            font-size: 12px;
            text-align: center;
        }

        .sd-upload.drag-over {
            border-color: #ffd17a;
            background: #d18d3a20;
        }

        .sd-upload input[type="file"] {
            max-width: 100%;
            margin-top: 8px;
            color: #d7d9da;
        }

        .sd-upload select {
            max-width: 100%;
            margin: 0 4px;
            padding: 5px;
            border: 1px solid #55595b;
            border-radius: 3px;
            background: #17191a;
            color: #eee;
        }

        .sd-directory {
            margin-left: 10px;
            border-left: 1px solid #ffffff20;
            padding-left: 8px;
        }

        .sd-directory.drag-over > .sd-directory-header,
        .sd-root-directory.drag-over > .sd-directory-header {
            border-radius: 3px;
            background: #d18d3a35;
            outline: 1px dashed #ffd17a;
        }

        .sd-directory-header {
            display: flex;
            align-items: center;
            gap: 8px;
            padding: 7px 9px;
            border-bottom: 1px solid #ffffff12;
            color: #e8ad58;
            font-size: 13px;
        }

        .sd-directory-title {
            flex: 1;
            overflow-wrap: anywhere;
        }

        .sd-action-button {
            min-height: 0;
            padding: 5px 8px;
            font-size: 11px;
        }

        button.sd-action-button::after {
            content: none;
        }

        .sd-delete-button {
            min-height: 0;
            padding: 5px 8px;
            border-color: #8c4540;
            background: linear-gradient(#984c45, #612d2a);
            font-size: 11px;
        }

        button.sd-delete-button::after {
            content: none;
        }

        .sd-delete-button:hover {
            border-color: #d4776c;
            background: #984c45;
            color: #fff;
        }

        .aux-controls {
            margin-top: 18px;
            padding-top: 13px;
            border-top: 1px solid #ffffff20;
        }

        .aux-controls input[type="text"] {
            width: min(68%, 330px);
            padding: 8px;
            border: 1px solid #141516;
            border-radius: 3px;
            background: #17191a;
            color: #eee;
        }

        .aux-controls input[type="submit"] {
            padding: 8px 12px;
            border: 1px solid #9a6b30;
            border-radius: 3px;
            background: #71491f;
            color: #fff2d6;
            cursor: pointer;
        }

        .utility-links {
            margin-top: 12px;
            color: #8e9293;
            font-size: 12px;
            line-height: 1.9;
        }

        #footer {
            margin-top: 12px;
            color: #8e9293;
            font-size: 10px;
            text-align: right;
        }

        @media (max-width: 420px) {
            body {
                margin: 10px auto;
                padding: 0 8px 30px;
            }

            .radio {
                padding: 13px;
            }

            .buttonscontainer {
                gap: 5px;
            }

            button {
                min-height: 58px;
                font-size: 20px;
            }
        }
    </style>
    <link href="https://fonts.cdnfonts.com/css/lcd" rel="stylesheet">
    <script>
        // develope is easier local
        var host = 'A1S-Radio-448026455F34.home'
        host = 'a1s-radio-9cfab1f7a608.home'
        // host = 'a1s-radio-d0f7b1f7a608.home'
        host = 'a1s-radio-0cd53027843c.home'
        var websocket;

        // borrowed from https://gist.github.com/g1eb/62d9a48164fe7336fdf4845e22ae3d2c
        function convertTime(seconds) {
            var seconds = parseInt(seconds, 10)
            var hours = Math.floor(seconds / 3600)
            var minutes = Math.floor((seconds - (hours * 3600)) / 60)
            var seconds = seconds - (hours * 3600) - (minutes * 60)
            if (!!hours) {
                if (!!minutes) {
                    return `${hours}h ${minutes}m ${seconds}s`
                } else {
                    return `${hours}h ${seconds}s`
                }
            }
            if (!!minutes) {
                return `${minutes}m ${seconds}s`
            }
            return `${seconds}s`
        }
        switch (window.location.protocol) {
            case 'http:':
            case 'https:':
                if (window.location.host.split(':')[0] != '127.0.0.1') {
                    host = window.location.host
                }
                break;
            default:
        }

        document.title = document.title.replace("%HOSTNAME%", host);

        function highlightStation() {
            const curr = document.getElementById('currentPlaying').innerHTML;
            Array.prototype.forEach.call(document.getElementsByClassName('station'), function (element) {
                if (element.innerHTML.includes(curr)) {
                    element.style.backgroundColor = '#222288';
                } else {
                    element.style.backgroundColor = '';
                }
            }
            );
        }
        function scale(number, inMin, inMax, outMin, outMax) {
            return (number - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
        }

        websocket = new WebSocket('ws://' + host + '/ws');
        // websocket.onopen    = onOpen;
        // websocket.onclose   = onClose;
        // websocket.onmessage = onMessage; 

        function handleCommand(message) {
            console.debug("handleCommand:", message)
            if (message.includes("\t")) {
                var splitted = message.split("\t")
                var payload = message.substring(splitted[0].length + 1).trim()
                // console.debug(splitted, splitted[0].length)
                // console.debug("+" + payload + "+")
                switch (splitted[0]) {
                    case 'C':
                        document.getElementById('currentPlaying').innerHTML = payload
                        document.getElementById('station').innerHTML = '&#x2047;'
                        document.getElementById('streamInfo').innerHTML = '&#x2047;'
                        document.title = '???' + document.title.substring(document.title.lastIndexOf(' - '))
                        highlightStation()
                        break
                    case 'V':
                        document.getElementById('volume-bar-label').textContent = splitted[1]
                        var percentage = scale(parseInt(splitted[1]), 0, parseInt(splitted[2]), 0, 100) ;
                        document.getElementById('volume-bar-fill').style.width = percentage + '%'
                        var volSlider = document.getElementById('volume')
                        volSlider.max = parseInt(splitted[2].toString())
                        if (volSlider.value != parseInt(splitted[1].toString())) {
                            volSlider.value = parseInt(splitted[1].toString())
                        }
                        break
                    case 'ASTA':
                        if (payload.length > 0) {
                            document.getElementById('station').textContent = payload
                            document.title = payload + document.title.substring(document.title.lastIndexOf(' - '))
                        }
                        break
                    case 'ASTT':
                        if (payload.length > 0) {
                            document.getElementById('streamInfo').textContent = payload
                            document.title = payload + document.title.substring(document.title.lastIndexOf(' - '))
                        }
                        break
                    default:
                        // console.debug("unhandled websocket:", event.data)
                        break
                }
            }
        }

        websocket.addEventListener("message", (event) => {
            // console.log(event.data)
            if (event.data.toString().includes("\t")) {
                handleCommand(event.data.toString())
            }
        });
        var xhrConfig = new XMLHttpRequest();
        xhrConfig.addEventListener("load", function () {
            var configJSon = JSON.parse(this.responseText)
            //var stations = this.responseText.trim().split("\n");
            // console.log(configJSon)
            configJSon.stations.forEach((station) => {
                var stationsDiv = document.getElementById('stations');
                var singleStationContainer = document.createElement('div');
                singleStationContainer.className = 'singleStationContainer'
                var ldiv = document.createElement('div');
                ldiv.className = 'station'
                ldiv.innerHTML = station.name + ' (' + station.url + ')';
                var playdiv = document.createElement('div');
                playdiv.innerHTML = '&#x25B6;';
                playdiv.className = 'playStationButton';
                playdiv.onclick = function () {
                    var xhr = new XMLHttpRequest();
                    xhr.timeout = 2000;
                    xhr.open("GET", "http://" + host + "/playurl?playurl=" + station.url, true);
                    xhr.send();
                };
                ldiv.onclick = playdiv.onclick;
                singleStationContainer.appendChild(playdiv);
                singleStationContainer.appendChild(ldiv);
                stationsDiv.appendChild(singleStationContainer);
            });
            highlightStation()
        });
        xhrConfig.open("GET", "http://" + host + "/config.json");
        xhrConfig.send();

        function loadSdFiles(statusMessage) {
            var sdSection = document.getElementById('sd-section');
            var sdFilesDiv = document.getElementById('sd-files');
            var sdFilesStatus = document.getElementById('sd-files-status');
            var sdUsageLabel = document.getElementById('sd-usage-label');
            var sdUsageBar = document.getElementById('sd-usage-bar');
            var sdUsageFill = document.getElementById('sd-usage-fill');
            sdFilesDiv.textContent = "";
            var xhrSd = new XMLHttpRequest();
            xhrSd.addEventListener("load", function () {
                if (xhrSd.status !== 200) {
                    return;
                }

                var sdContent;
                try {
                    sdContent = JSON.parse(xhrSd.responseText);
                } catch (error) {
                    return;
                }
                if (!sdContent || !Array.isArray(sdContent.files)) {
                    return;
                }

                sdSection.style.display = "";
                var totalBytes = Number(sdContent.totalBytes);
                var usedBytes = Number(sdContent.usedBytes);
                if (totalBytes > 0 && isFinite(usedBytes) && usedBytes >= 0) {
                    var usedPercent = Math.min(100, usedBytes / totalBytes * 100);
                    sdUsageLabel.textContent = formatBytes(usedBytes) + " used of "
                        + formatBytes(totalBytes) + " (" + usedPercent.toFixed(1) + "%)";
                    sdUsageBar.setAttribute('aria-valuenow', usedPercent.toFixed(1));
                    sdUsageBar.setAttribute('aria-valuetext', sdUsageLabel.textContent);
                    sdUsageFill.style.width = usedPercent + "%";
                } else {
                    sdUsageLabel.textContent = "SD card usage unavailable.";
                    sdUsageBar.setAttribute('aria-valuenow', "0");
                    sdUsageBar.setAttribute('aria-valuetext', sdUsageLabel.textContent);
                    sdUsageFill.style.width = "0";
                }

                var files = sdContent.files;
                var directories = Array.isArray(sdContent.directories) ? sdContent.directories : [];
                if (files.length === 0 && directories.length === 0) {
                    sdFilesStatus.textContent = statusMessage || "No files or folders found.";
                    return;
                }

                sdFilesStatus.textContent = statusMessage || "";
                var rootDirectory = { path: "/", children: Object.create(null), files: [] };
                function ensureDirectory(directoryPath) {
                    var currentDirectory = rootDirectory;
                    var currentPath = "";
                    directoryPath.split('/').forEach(function (part) {
                        if (!part) {
                            return;
                        }
                        currentPath += "/" + part;
                        if (!currentDirectory.children[part]) {
                            currentDirectory.children[part] = {
                                path: currentPath,
                                children: Object.create(null),
                                files: []
                            };
                        }
                        currentDirectory = currentDirectory.children[part];
                    });
                    return currentDirectory;
                }

                directories.forEach(function (directoryPath) {
                    ensureDirectory(directoryPath);
                });
                files.forEach(function (filePath) {
                    var separator = filePath.lastIndexOf('/');
                    var parentPath = separator > 0 ? filePath.substring(0, separator) : "/";
                    ensureDirectory(parentPath).files.push(filePath);
                });

                var uploadFolder = document.getElementById('sd-upload-folder');
                uploadFolder.textContent = "";
                var rootOption = document.createElement('option');
                rootOption.value = "/";
                rootOption.textContent = "SD card root";
                uploadFolder.appendChild(rootOption);
                function appendFolderOptions(directory) {
                    Object.keys(directory.children).sort().forEach(function (name) {
                        var child = directory.children[name];
                        var option = document.createElement('option');
                        option.value = child.path;
                        option.textContent = child.path;
                        uploadFolder.appendChild(option);
                        appendFolderOptions(child);
                    });
                }
                appendFolderOptions(rootDirectory);

                function createFolderButton(parentPath) {
                    var button = document.createElement('button');
                    button.type = 'button';
                    button.className = 'sd-action-button';
                    button.textContent = '+ Folder';
                    button.setAttribute('aria-label', 'Create folder in ' + parentPath);
                    button.onclick = function () {
                        var folderName = window.prompt('New folder name in ' + parentPath + ':');
                        if (folderName === null || folderName.trim() === "") {
                            return;
                        }

                        var xhrFolder = new XMLHttpRequest();
                        xhrFolder.addEventListener("load", function () {
                            if (xhrFolder.status === 200) {
                                loadSdFiles("Created folder " + folderName + ".");
                            } else {
                                sdFilesStatus.textContent = xhrFolder.responseText || "Could not create folder.";
                            }
                        });
                        xhrFolder.addEventListener("error", function () {
                            sdFilesStatus.textContent = "Could not reach the radio.";
                        });
                        xhrFolder.open("POST", "http://" + host + "/sd-create-folder?path="
                            + encodeURIComponent(parentPath) + "&name=" + encodeURIComponent(folderName.trim()), true);
                        xhrFolder.send();
                    };
                    return button;
                }

                function renderFile(filePath, parent) {
                    var singleFileContainer = document.createElement('div');
                    singleFileContainer.className = 'singleStationContainer';

                    var isMp3 = filePath.toLowerCase().endsWith('.mp3');
                    if (isMp3) {
                        var playButton = document.createElement('div');
                        playButton.innerHTML = '&#x25B6;';
                        playButton.className = 'playStationButton';
                        playButton.onclick = function () {
                            var xhrPlay = new XMLHttpRequest();
                            xhrPlay.timeout = 5000;
                            xhrPlay.addEventListener("load", function () {
                                sdFilesStatus.textContent = xhrPlay.status === 200
                                    ? "Playing " + filePath
                                    : "Could not play " + filePath;
                            });
                            xhrPlay.addEventListener("error", function () {
                                sdFilesStatus.textContent = "Could not reach the radio.";
                            });
                            xhrPlay.open("GET", "http://" + host + "/playsd?file=" + encodeURIComponent(filePath), true);
                            xhrPlay.send();
                        };
                        singleFileContainer.appendChild(playButton);
                    }

                    var filename = document.createElement('div');
                    filename.className = isMp3 ? 'station' : 'sd-directory-title';
                    filename.textContent = filePath.substring(filePath.lastIndexOf('/') + 1);
                    filename.title = filePath;
                    if (isMp3) {
                        filename.onclick = playButton.onclick;
                    }

                    var deleteButton = document.createElement('button');
                    deleteButton.type = 'button';
                    deleteButton.className = 'sd-delete-button';
                    deleteButton.innerHTML = '&#x1F5D1;';
                    deleteButton.setAttribute('aria-label', 'Delete ' + filePath);
                    deleteButton.onclick = function () {
                        if (!window.confirm('Are you sure you want to delete "' + filePath + '"?')) {
                            return;
                        }

                        var xhrDelete = new XMLHttpRequest();
                        xhrDelete.addEventListener("load", function () {
                            if (xhrDelete.status === 200) {
                                loadSdFiles("Deleted " + filePath + ".");
                            } else {
                                sdFilesStatus.textContent = "Could not delete " + filePath + ".";
                            }
                        });
                        xhrDelete.addEventListener("error", function () {
                            sdFilesStatus.textContent = "Could not reach the radio.";
                        });
                        xhrDelete.open("POST", "http://" + host + "/sd-delete?file=" + encodeURIComponent(filePath), true);
                        xhrDelete.send();
                    };

                    singleFileContainer.appendChild(filename);
                    singleFileContainer.appendChild(deleteButton);
                    parent.appendChild(singleFileContainer);
                }

                function renderDirectory(directory, parent, isRoot) {
                    var directoryContainer = document.createElement('div');
                    directoryContainer.className = isRoot ? 'sd-root-directory' : 'sd-directory';
                    directoryContainer.addEventListener('dragover', function (event) {
                        event.preventDefault();
                        event.stopPropagation();
                        directoryContainer.classList.add('drag-over');
                    });
                    directoryContainer.addEventListener('dragleave', function (event) {
                        event.stopPropagation();
                        if (!event.relatedTarget || !directoryContainer.contains(event.relatedTarget)) {
                            directoryContainer.classList.remove('drag-over');
                        }
                    });
                    directoryContainer.addEventListener('drop', function (event) {
                        event.preventDefault();
                        event.stopPropagation();
                        directoryContainer.classList.remove('drag-over');
                        uploadSdFile(event.dataTransfer.files[0], directory.path);
                    });

                    var header = document.createElement('div');
                    header.className = 'sd-directory-header';
                    var title = document.createElement('div');
                    title.className = 'sd-directory-title';
                    title.textContent = isRoot ? "SD card root" : directory.path.substring(directory.path.lastIndexOf('/') + 1);
                    header.appendChild(title);
                    header.appendChild(createFolderButton(directory.path));
                    directoryContainer.appendChild(header);

                    Object.keys(directory.children).sort().forEach(function (name) {
                        renderDirectory(directory.children[name], directoryContainer, false);
                    });
                    directory.files.sort().forEach(function (filePath) {
                        renderFile(filePath, directoryContainer);
                    });
                    parent.appendChild(directoryContainer);
                }

                renderDirectory(rootDirectory, sdFilesDiv, true);
            });
            xhrSd.addEventListener("error", function () {
                sdSection.style.display = "none";
            });
            xhrSd.open("GET", "http://" + host + "/sd-content", true);
            xhrSd.send();
        }

        function uploadSdFile(file, targetFolder) {
            if (!file) {
                return;
            }

            var sdFilesStatus = document.getElementById('sd-files-status');
            var uploadFolder = targetFolder || document.getElementById('sd-upload-folder').value;
            var xhrUpload = new XMLHttpRequest();
            xhrUpload.upload.addEventListener("progress", function (event) {
                if (event.lengthComputable) {
                    var progress = Math.round(event.loaded / event.total * 100);
                    sdFilesStatus.textContent = "Uploading " + file.name + " (" + progress + "%)...";
                }
            });
            xhrUpload.addEventListener("load", function () {
                if (xhrUpload.status === 200) {
                    loadSdFiles("Uploaded " + file.name + " to "
                        + (uploadFolder === "/" ? "SD card root" : uploadFolder) + ".");
                } else {
                    sdFilesStatus.textContent = "Upload failed: " + (xhrUpload.responseText || file.name);
                }
            });
            xhrUpload.addEventListener("error", function () {
                sdFilesStatus.textContent = "Could not reach the radio.";
            });

            var formData = new FormData();
            formData.append('file', file, file.name);
            xhrUpload.open("POST", "http://" + host + "/sd-upload?path=" + encodeURIComponent(uploadFolder), true);
            xhrUpload.send(formData);
        }

        function formatBytes(bytes) {
            var units = ['B', 'KB', 'MB', 'GB', 'TB'];
            var unitIndex = 0;
            while (bytes >= 1024 && unitIndex < units.length - 1) {
                bytes /= 1024;
                unitIndex++;
            }
            return (unitIndex === 0 ? bytes : bytes.toFixed(1)) + ' ' + units[unitIndex];
        }

        function volumeSliderOnChange(val) {
            //document.getElementById('textInput').value=val; 
            var xhrData = new XMLHttpRequest();
            xhrData.open("GET", "http://" + host + "/volume?v=" + val);
            xhrData.send();
        }

        const loadFooter = function () {
            var xhrData = new XMLHttpRequest();
            xhrData.addEventListener("load", function () {
                var dataJson = JSON.parse(this.responseText)
                var footer = document.getElementById('footer')
                footer.innerHTML = '<small>'
                    + convertTime(dataJson.uptime / 1000) + ' &centerdot; '
                    + dataJson.rssi + 'dBm &centerdot; '
                    + (dataJson.FreeHeap / 1024).toFixed(3) + 'kb &centerdot; (min: '
                    + (dataJson.MinFreeHeap / 1024).toFixed(3) + 'kb) &centerdot; '
                    + dataJson.compile_date + '</small></i>'
            });
            xhrData.open("GET", "http://" + host + "/data.json");
            xhrData.send();
        }
        const interval = setInterval(loadFooter, 10 * 1000);

        document.addEventListener('DOMContentLoaded', function() {     
            loadSdFiles();
            var sdDropZone = document.getElementById('sd-drop-zone');
            var sdUploadInput = document.getElementById('sd-upload-input');
            sdUploadInput.addEventListener('change', function () {
                uploadSdFile(sdUploadInput.files[0]);
                sdUploadInput.value = "";
            });
            sdDropZone.addEventListener('dragover', function (event) {
                event.preventDefault();
                sdDropZone.classList.add('drag-over');
            });
            sdDropZone.addEventListener('dragleave', function () {
                sdDropZone.classList.remove('drag-over');
            });
            sdDropZone.addEventListener('drop', function (event) {
                event.preventDefault();
                sdDropZone.classList.remove('drag-over');
                uploadSdFile(event.dataTransfer.files[0]);
            });
            loadFooter()
        });
    </script>
</head>

<body>
    <main class="radio">
        <div class="radio-header"><strong>A1S &#x2022; AUDIO</strong><span>Digital stereo</span></div>
        <div class="display">
            <div id="streamInfo" class="lcd"></div>
            <div id="station" class="smalllcd"></div>
            <div id="currentPlaying" class="smalllcd"></div>
        </div>
        <div class="volume-section">
            <span>VOL</span>
            <div class="volume-control">
                <div id="volume-bar" class="volume-bar">
                    <div id="volume-bar-label" class="centered">&nbsp;</div>
                    <div id="volume-bar-fill" class="volume-bar-fill">&nbsp;</div>
                </div>
                <input type="range" id="volume" name="volume" min="0" max="100"
                    onchange="volumeSliderOnChange(this.value);" />
            </div>
        </div>
        <div id="buttons" class="buttonscontainer">
            <button onclick="websocket.send('stationdown')">&#x23EE;</button>
            <button onclick="websocket.send('voldown')">&#x1f509;</button>
            <button onclick="websocket.send('playpause')">&#x23ef;</button>
            <button onclick="websocket.send('volup')">&#x1F50A;</button>
            <button onclick="websocket.send('stationup')">&#x23ED;</button>
        </div>
        <div class="section-label">Preset stations</div>
        <div id="stations"></div>
        <div id="sd-section" style="display: none;">
            <div class="section-label">SD card files</div>
            <div class="sd-usage">
                <div id="sd-usage-label"></div>
                <div id="sd-usage-bar" class="sd-usage-bar" role="progressbar" aria-label="SD card storage"
                    aria-valuemin="0" aria-valuemax="100">
                    <div id="sd-usage-fill" class="sd-usage-fill"></div>
                </div>
            </div>
            <div id="sd-files-status" class="smalllcd"></div>
            <div id="sd-drop-zone" class="sd-upload">
                Drop a file here or choose a file to upload.
                <label for="sd-upload-folder">Upload to
                    <select id="sd-upload-folder">
                        <option value="/">SD card root</option>
                    </select>
                </label>
                <input id="sd-upload-input" type="file" aria-label="Choose a file to upload">
            </div>
            <div id="sd-files"></div>
        </div>
        <div class="aux-controls">
            <div class="section-label">Tune to URL</div>
            <form action="playurl" target="dummy">
                <input type="text" name="playurl">
                <input type="submit" value="PLAY URL">
            </form>
        </div>
        <div class="utility-links">
            <a href="https://github.com/crathje/ESP32_A1S_Radio">github</a> &#x00B7;
            <a href="/config">config</a> &#x00B7;
            <a href="/update">update</a> &#x00B7;
            <a href="/data.json">data</a> &#x00B7;
            <a href="/sd-content">SD Content</a> &#x00B7;
            <a href="/resetwifi">reset WiFi</a> &#x00B7;            
            amp <a href="/amp?enable=1">on</a>/<a href="/amp?enable=0">off</a>            
        </div>
        <div id="footer"></div>
    </main>

    <iframe src="" name="dummy" style="visibility:hidden;"></iframe>
</body>

</html>
    )rawliteral";

#define _DEFAULT_GPIO_SPDIFF_OUTPUT 12
// YB-ESP32-S3-AMP
// "IIC_EXTERNAL_CLK": 10,
// "IIC_EXTERNAL_DATA": 9,
// "ROTARY_ENCODER_A_CLK_PIN": 8,
// "ROTARY_ENCODER_B_DT_PIN": 4,
// "ROTARY_ENCODER_BUTTON_PIN": 3,
// "ROTARY_ENCODER_STEPS": 2,
// "volume": 10,

const char _DEFAULT_CONFIG[] PROGMEM = R"rawliteral(
{
  "volume": 60,
  "hostname": "",
  "GPIO_SPDIFF_OUTPUT": -1,
  "GPIO_PA_EN_EXTERNAL": -1,
  "GPIO_PA_EN_EXTERNAL_PIN_MODE": 1,
  "GPIO_PA_EN_EXTERNAL_ACTIVE": 0,
  "SCREEN_WIDTH": 128,
  "SCREEN_HEIGHT": 32,
  "IIC_EXTERNAL_CLK": 5,
  "IIC_EXTERNAL_DATA": 18,
  "ROTARY_ENCODER_A_CLK_PIN": 22,
  "ROTARY_ENCODER_B_DT_PIN": 19,
  "ROTARY_ENCODER_BUTTON_PIN": 23,
  "ROTARY_ENCODER_STEPS": 2,
  "FORCE_MONO": 0,
  "ENABLE_SD_CARD": 0,
  "TIMEZONE_STRING": "Europe%2FBerlin",
  "stations": [
    {
      "name": "Radio Rock Norge",
      "url": "http://live-bauerno.sharp-stream.com/radiorock_no_mp3?direct=true",
      "metadata": "https://listenapi.planetradio.co.uk/api9.2/nowplaying/rro"
    },
    {
      "name": "Bob SH",
      "url": "http://streams.radiobob.de/bob-shlive/mp3-128/streams.radiobob.de/play.m3u"
    },
    {
      "name": "Delta Foehnfrisur",
      "url": "http://streams.deltaradio.de/delta-foehnfrisur/mp3-128/streams.deltaradio.de/play.m3u"
    },
    {
      "name": "Bob Metal",
      "url": "http://streams.radiobob.de/bob-metal/mp3-128/streams.radiobob.de/play.m3u"
    },
    {
      "name": "NDR2",
      "url": "http://www.ndr.de/resources/metadaten/audio/m3u/ndr2_sh.m3u"
    },
    {
      "name": "Bob Alternative",
      "url": "http://streams.radiobob.de/bob-alternative/mp3-128/streams.radiobob.de/play.m3u"
    },
    {
      "name": "Bob Symphmetal",
      "url": "http://streams.radiobob.de/symphmetal/mp3-192/streams.radiobob.de/play.m3u"
    },
    {
      "name": "laut.fm/metal",
      "url": "http://stream.laut.fm/metal"
    },
    {
      "name": "antenne/hair",
      "url": "https://stream.rockantenne.de/hair-metal/stream/mp3"
    },
    {
      "name": "Gold905",
      "url": "https://22903.live.streamtheworld.com/GOLD905AAC.aac"
    }
  ]
}
)rawliteral";

#endif