#include <Arduino.h>

#ifndef __STYLE_H
#define __STYLE_H

const char index_css[] PROGMEM = R"rawliteral(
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
)rawliteral";

#endif // __STYLE_H
