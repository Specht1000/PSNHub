import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Effects
import QtCore

ApplicationWindow {
    id: root
    width: 1440; height: 360
    minimumWidth: 960; minimumHeight: 240
    visible: true
    title: "PSNHub — Trophy collection"
    color: ps.black
    palette.window: ps.dialog
    palette.windowText: ps.text
    palette.base: ps.deep
    palette.text: ps.text
    palette.button: ps.line
    palette.buttonText: ps.text
    palette.highlight: ps.accent
    palette.highlightedText: "#ffffff"
    palette.placeholderText: ps.muted
    font.pixelSize: 18
    // Owner preferences, kept between launches: colour theme and language.
    property string theme: "blue"   // black | blue | white
    property string lang: "pt"      // pt | en
    Settings { category: "appearance"; property alias theme: root.theme; property alias lang: root.lang; property alias clock24: root.clock24 }
    function t(en, pt) { return lang === "pt" ? pt : en }
    // PlayStation-inspired palettes: brand blue, PS5 accent blue, focus and neutral greys.
    QtObject {
        id: ps
        readonly property bool light: root.theme === "white"
        readonly property bool dark: root.theme === "black"
        readonly property color black: light ? "#dfe5ee" : "#000000"
        readonly property color deep: light ? "#d5dce7" : dark ? "#0b0b0d" : "#00091a"
        readonly property color brand: light ? "#cdd7e6" : dark ? "#121214" : "#003791"
        readonly property color accent: "#0070d1"
        readonly property color focus: light ? "#003791" : "#ffffff"
        readonly property color onFocus: light ? "#ffffff" : "#000000"
        readonly property color glow: light ? "#0062b8" : "#53b1ff"
        readonly property color text: light ? "#1a2638" : "#ffffff"
        readonly property color subtext: light ? "#33435c" : dark ? "#c8c8cc" : "#c5cdd8"
        readonly property color muted: light ? "#5f6d82" : dark ? "#8c8c94" : "#8f9bb0"
        readonly property color card: light ? "#b3f2f5f9" : dark ? "#cc141416" : "#cc0d1a2e"
        readonly property color cardHover: light ? "#e6f5f7fb" : dark ? "#cc222226" : "#cc16294a"
        readonly property color line: light ? "#bcc7d6" : dark ? "#2c2c32" : "#2b3d5c"
        readonly property color hover: light ? "#14003791" : "#14ffffff"
        readonly property color pressed: light ? "#26003791" : "#26ffffff"
        readonly property color dialog: light ? "#eef1f6" : dark ? "#141416" : "#0d1626"
        readonly property color platinum: light ? "#2f6fc4" : "#7fb6ff"   // PSN platinum blue
        readonly property color gold: light ? "#a87700" : "#e7b53b"
        readonly property color silver: light ? "#6f7b88" : "#b8c3cf"
        readonly property color bronze: light ? "#9a5530" : "#c47a4a"
        readonly property color lines: light ? "#0070d1" : "#53b1ff"
    }
    property int selectedTab: 0

    // ------------------------------------------------------------ controller navigation
    // "pad": the focused item shows an aura and moves with the d-pad/stick.
    // "touch": set from C++ on any touch or click; the aura disappears until
    // the next controller input.
    property string inputMode: "touch"
    property Item navItem: null

    function navIsButton(o) { return o && ("autoExclusive" in o) && typeof o.clicked === "function" }
    function navTypeIs(o, name) { return o && String(o).indexOf(name) === 0 }
    // Item that reacts to a tap: a button, an item with a TapHandler, or the
    // parent of a MouseArea. Returns the function that activates it, or null.
    function navAction(it) {
        if (!it.visible || !it.enabled || it.width < 8 || it.height < 8) return null
        if (navIsButton(it)) return function() { it.clicked() }
        if (navTypeIs(it, "QQuickMouseArea")) return null
        for (let i = 0; i < it.data.length; i++) {
            const d = it.data[i]
            if (navTypeIs(d, "QQuickTapHandler") && d.enabled) return function() { d.tapped(null, Qt.LeftButton) }
            if (navTypeIs(d, "QQuickMouseArea") && d.enabled && d.visible && d.width >= it.width - 2 && d.height >= it.height - 2)
                return function() { d.clicked(null) }
        }
        return null
    }
    // Visible on screen: inside the window and inside every clipping ancestor.
    function navOnScreen(it) {
        const c = it.mapToItem(null, it.width / 2, it.height / 2)
        if (c.x < 0 || c.y < 0 || c.x > root.width || c.y > root.height) return false
        for (let p = it.parent; p; p = p.parent) {
            if (!p.clip) continue
            const q = p.mapFromItem(null, c.x, c.y)
            if (q.x < 0 || q.y < 0 || q.x > p.width || q.y > p.height) return false
        }
        return true
    }
    function navCollect(it, out) {
        if (!it || !it.visible || it === navAura) return
        if (navAction(it) && navOnScreen(it)) out.push(it)
        for (let i = 0; i < it.children.length; i++) navCollect(it.children[i], out)
    }
    function navCandidates() {
        const out = []
        // An open dialog takes the navigation.
        if (loginDialog.opened) navCollect(loginDialog.contentItem, out)
        if (out.length === 0) navCollect(scene, out)
        return out
    }
    function navCenter(it) { return it.mapToItem(null, it.width / 2, it.height / 2) }
    function navScroll(dir) {
        for (let p = navItem ? navItem.parent : null; p; p = p.parent) {
            if (!("contentY" in p) || !("contentHeight" in p)) continue
            const step = 160
            if ((dir === "down" || dir === "up") && p.contentHeight > p.height) {
                p.contentY = Math.max(p.originY, Math.min(p.originY + p.contentHeight - p.height, p.contentY + (dir === "down" ? step : -step)))
                return true
            }
            if ((dir === "left" || dir === "right") && p.contentWidth > p.width) {
                p.contentX = Math.max(p.originX, Math.min(p.originX + p.contentWidth - p.width, p.contentX + (dir === "right" ? step : -step)))
                return true
            }
        }
        return false
    }
    function navMove(dir, retry) {
        const items = navCandidates()
        if (items.length === 0) return
        if (!navItem || items.indexOf(navItem) < 0) {
            // Start at the top-left item of what is on screen.
            items.sort(function(a, b) { const ca = navCenter(a), cb = navCenter(b); return (ca.y - cb.y) * 4 + (ca.x - cb.x) })
            navItem = items[0]; return
        }
        const from = navCenter(navItem)
        let best = null, bestScore = 1e9
        for (const it of items) {
            if (it === navItem) continue
            const c = navCenter(it), dx = c.x - from.x, dy = c.y - from.y
            const main = dir === "left" ? -dx : dir === "right" ? dx : dir === "up" ? -dy : dy
            const side = (dir === "left" || dir === "right") ? Math.abs(dy) : Math.abs(dx)
            if (main < 4) continue
            const score = main + side * 2
            if (score < bestScore) { bestScore = score; best = it }
        }
        if (best) navItem = best
        else if (!retry && navScroll(dir)) Qt.callLater(function() { root.navMove(dir, true) })
    }
    // Controller input, from the ESP32-S3 serial link or the keyboard.
    function padInput(name) {
        if (inputMode !== "pad") {
            inputMode = "pad"
            if (navItem && navCandidates().indexOf(navItem) >= 0) return   // first input only shows the aura
            navItem = null
            if (name !== "home") { navMove("down"); return }
        }
        switch (name) {
        case "up": case "down": case "left": case "right": navMove(name); break
        case "confirm": { const a = navItem ? navAction(navItem) : null; if (a) a(); break }
        case "back":
            if (loginDialog.opened) loginDialog.close()
            else selectedTab = 0
            break
        case "prev": selectedTab = (selectedTab + 5) % 6; navItem = null; break
        case "next": selectedTab = (selectedTab + 1) % 6; navItem = null; break
        case "home": selectedTab = 0; navItem = null; break
        }
    }
    onSelectedTabChanged: if (inputMode === "pad") Qt.callLater(function() { if (!root.navItem || root.navCandidates().indexOf(root.navItem) < 0) { root.navItem = null; root.navMove("down") } })

    // The aura around the focused item (controller mode only).
    Rectangle {
        id: navAura
        parent: Overlay.overlay
        z: 1000
        visible: root.inputMode === "pad" && !!root.navItem && root.navItem.visible
        property rect r: Qt.rect(0, 0, 0, 0)
        x: r.x - 6; y: r.y - 6; width: r.width + 12; height: r.height + 12
        radius: 16; color: "transparent"
        border.width: 3; border.color: ps.focus
        Behavior on x { NumberAnimation { duration: 90; easing.type: Easing.OutCubic } }
        Behavior on y { NumberAnimation { duration: 90; easing.type: Easing.OutCubic } }
        Behavior on width { NumberAnimation { duration: 90 } }
        Behavior on height { NumberAnimation { duration: 90 } }
        Rectangle {   // soft outer glow, pulsing
            anchors.fill: parent; anchors.margins: -5; radius: 21
            color: "transparent"; border.width: 5; border.color: ps.glow
            SequentialAnimation on opacity {
                running: navAura.visible; loops: Animation.Infinite
                NumberAnimation { from: 0.15; to: 0.55; duration: 900; easing.type: Easing.InOutSine }
                NumberAnimation { from: 0.55; to: 0.15; duration: 900; easing.type: Easing.InOutSine }
            }
        }
        // Follows the item while lists scroll or the window resizes.
        Timer {
            interval: 33; repeat: true; running: navAura.visible || root.inputMode === "pad"
            onTriggered: {
                const it = root.navItem
                if (!it) return
                const p = it.mapToItem(navAura.parent, 0, 0), q = it.mapToItem(navAura.parent, it.width, it.height)
                navAura.r = Qt.rect(p.x, p.y, q.x - p.x, q.y - p.y)
            }
        }
    }
    Binding { target: spotify; property: "active"; value: root.selectedTab === 6 }
    property double nowMs: Date.now()
    Timer { interval: 500; repeat: true; running: root.selectedTab === 6 && !!spotify.player.playing; onTriggered: root.nowMs = Date.now() }
    function mmss(ms) { const s = Math.max(0, Math.floor(ms / 1000)); return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0") }
    property var selectedGame: null
    property int trophyFilter: 0
    property var stats: dashboard.stats
    property var deep: dashboard.deepStats
    property int planFilter: 0
    readonly property var planFilters: [
        [["For you", "Para você"], i => true], [["Started", "Já comecei"], i => i.status === "started"], [["Not started", "Novos p/ você"], i => i.status === "new"],
        [["Quick", "Rápidas"], i => i.hours >= 0 && i.hours <= 15], [["Easy", "Fáceis"], i => i.level >= 0 && i.level <= 3], [["Offline", "Offline"], i => !i.needsOnline]
    ]
    property int planPage: 0
    readonly property int planPageSize: 12
    readonly property var planAll: (dashboard.plan.items || []).filter(planFilters[planFilter][1])
    readonly property int planPages: Math.max(1, Math.ceil(planAll.length / planPageSize))
    readonly property var planItems: planAll.slice((planPage % planPages) * planPageSize, (planPage % planPages + 1) * planPageSize)
    property int statsYear: -1   // -1: last 12 months
    property int deviceTick: 0
    function formatDate(iso) { return iso ? Qt.formatDate(new Date(iso), lang === "pt" ? "dd/MM/yyyy" : "MMM d, yyyy") : "" }
    function describe(item, withRate) {
        if (!deep.complete) return "…"
        if (!item) return "—"
        return (item.name ? item.name + "  ·  " : "") + item.game + "  ·  " + (withRate ? Number(item.rate).toFixed(1) + "%" : formatDate(item.date))
    }
    function duration(hours) { return hours < 1 ? Math.round(hours * 60) + " min" : hours < 48 ? hours + " h" : Math.round(hours / 24) + t(" days", " dias") }
    function tierColor(type) { return type === "platinum" ? ps.platinum : type === "gold" ? ps.gold : type === "silver" ? ps.silver : ps.bronze }
    function openGame(game) { selectedGame = game; dashboard.loadTrophies(game.id, game.platform) }
    // Any game card opens its trophy list (Trophies tab); falls back to a name match in the library.
    function findGame(id, platform, name) {
        const lib = dashboard.library
        let game = id ? lib.find(g => g.id === id && (!platform || g.platform === platform)) : null
        if (!game && name) game = lib.find(g => g.name === name)
        if (!game && id && platform) game = { id: id, platform: platform, name: name || "", iconUrl: "" }
        return game || null
    }
    function showTrophies(id, platform, name) {
        const game = findGame(id, platform, name)
        if (!game) return false
        openGame(game); selectedTab = 2
        return true
    }
    function reason(w) {
        return w.kind === "platinumed" ? t("You platinumed ", "Você platinou ") + w.value
             : w.kind === "franchise" ? t("A series you play", "Franquia que você joga")
             : w.kind === "roadmap" ? t("Also in your roadmap", "Também está no seu roadmap")
             : w.kind === "started" ? t("You already have ", "Você já tem ") + w.value + "%" : ""
    }
    property int gameIndex: 0
    property bool celebration: false
    property var profile: dashboard.profile
    property bool connectOnLaunch: false
    property bool clock24: true
    readonly property string clockFormat: clock24 ? "HH:mm:ss" : "h:mm:ss AP"
    property string clockText: Qt.formatTime(new Date(), clockFormat)
    onClockFormatChanged: clockText = Qt.formatTime(new Date(), clockFormat)
    property var notice: dashboard.notification
    property bool toastVisible: celebration || dashboard.notificationVisible
    property color trophyColor: notice.type === "gold" ? ps.gold : notice.type === "silver" ? ps.silver : notice.type === "bronze" ? ps.bronze : ps.platinum
    Timer { interval: 1000; repeat: true; running: true; onTriggered: root.clockText = Qt.formatTime(new Date(), root.clockFormat) }
    Component.onCompleted: { if (connectOnLaunch) loginDialog.open() }

    component HubText: Text {
        font.family: root.font.family
        font.weight: Font.Light
        font.hintingPreference: Font.PreferNoHinting
        renderType: Text.QtRendering
        renderTypeQuality: Text.HighRenderTypeQuality
        antialiasing: true
    }

    component HubButton: Button {
        id: control
        property bool selected: false
        implicitHeight: 52
        implicitWidth: Math.max(140, contentItem.implicitWidth + 44)
        hoverEnabled: true
        contentItem: HubText {
            text: control.text; font.pixelSize: 18
            color: control.selected ? ps.onFocus : ps.subtext
            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 26
            color: control.selected ? ps.focus : control.down ? ps.accent : control.hovered ? ps.pressed : "transparent"
            border.width: control.activeFocus ? 2 : 0; border.color: ps.glow
            Behavior on color { ColorAnimation { duration: 180 } }
        }
    }
    component StatCard: Rectangle {
        property string title
        default property alias content: body.data
        height: parent ? parent.height : 280
        radius: 22; color: ps.card; border.color: ps.line
        HubText { x: 22; y: 16; text: parent.title; color: ps.muted; font.pixelSize: 14; font.letterSpacing: 1.2 }
        Item { id: body; x: 22; y: 50; width: parent.width - 44; height: parent.height - 64 }
    }
    component SpotifyMark: Canvas {
        implicitWidth: 40; implicitHeight: 40
        onPaint: {
            const c = getContext("2d"); c.reset(); c.scale(width / 40, height / 40)
            c.fillStyle = "#1ed760"; c.beginPath(); c.arc(20, 20, 20, 0, Math.PI * 2); c.fill()
            c.strokeStyle = "#000"; c.lineCap = "round"
            const arcs = [[3.4, 14, 0.62], [2.8, 20, 0.5], [2.2, 26, 0.4]]
            for (const [w, y, k] of arcs) {
                c.lineWidth = w; c.beginPath()
                c.moveTo(20 - 12 * k * 1.6, y); c.quadraticCurveTo(20, y - 6 * k * 1.4, 20 + 12 * k * 1.6, y + 2.5 * k); c.stroke()
            }
        }
    }
    component MediaIcon: Canvas {
        property string kind: "play"
        property color tint: ps.text
        implicitWidth: 28; implicitHeight: 28
        onKindChanged: requestPaint(); onTintChanged: requestPaint()
        onPaint: {
            const c = getContext("2d"); c.reset(); c.scale(width / 28, height / 28)
            c.fillStyle = tint; c.strokeStyle = tint; c.lineWidth = 2.2; c.lineCap = "round"; c.lineJoin = "round"
            const tri = (x1, x2) => { c.beginPath(); c.moveTo(x1, 6); c.lineTo(x2, 14); c.lineTo(x1, 22); c.closePath(); c.fill() }
            if (kind === "play") tri(8, 22)
            else if (kind === "pause") { c.fillRect(8, 6, 4, 16); c.fillRect(16, 6, 4, 16) }
            else if (kind === "next") { tri(6, 18); c.fillRect(19, 6, 3, 16) }
            else if (kind === "prev") { c.beginPath(); c.moveTo(22, 6); c.lineTo(10, 14); c.lineTo(22, 22); c.closePath(); c.fill(); c.fillRect(6, 6, 3, 16) }
            else if (kind === "shuffle") {
                c.beginPath(); c.moveTo(4, 8); c.bezierCurveTo(12, 8, 14, 20, 22, 20); c.moveTo(4, 20); c.bezierCurveTo(12, 20, 14, 8, 22, 8); c.stroke()
                c.beginPath(); c.moveTo(19, 5); c.lineTo(23, 8); c.lineTo(19, 11); c.moveTo(19, 17); c.lineTo(23, 20); c.lineTo(19, 23); c.stroke()
            } else if (kind === "repeat" || kind === "repeat1") {
                c.beginPath(); c.moveTo(6, 13); c.lineTo(6, 9); c.lineTo(21, 9); c.moveTo(22, 15); c.lineTo(22, 19); c.lineTo(7, 19); c.stroke()
                c.beginPath(); c.moveTo(18, 6); c.lineTo(21, 9); c.lineTo(18, 12); c.moveTo(10, 16); c.lineTo(7, 19); c.lineTo(10, 22); c.stroke()
                if (kind === "repeat1") { c.font = "bold 9px sans-serif"; c.fillText("1", 11.5, 17) }
            }
        }
    }
    component Trophy: Canvas {
        property color tint: "#b3e8ff"
        implicitWidth: 64; implicitHeight: 64
        onTintChanged: requestPaint()
        onPaint: {
            const c = getContext("2d"); c.reset();
            c.scale(width / 64, height / 64);
            c.strokeStyle = tint; c.lineWidth = 2.8; c.lineJoin = "round"; c.lineCap = "round";
            c.beginPath(); c.moveTo(18, 12); c.lineTo(46, 12);
            c.lineTo(43, 30); c.quadraticCurveTo(32, 45, 21, 30); c.closePath(); c.stroke();
            c.beginPath(); c.moveTo(18, 16); c.lineTo(10, 16);
            c.quadraticCurveTo(8, 33, 23, 33); c.moveTo(46, 16); c.lineTo(54, 16);
            c.quadraticCurveTo(56, 33, 41, 33); c.stroke();
            c.beginPath(); c.moveTo(32, 39); c.lineTo(32, 50);
            c.moveTo(23, 52); c.lineTo(41, 52); c.stroke();
        }
    }
    Item {
        id: scene
        width: 1920; height: 480
        focus: true
        // Keyboard stands in for the controller on a desktop.
        Keys.onPressed: (event) => {
            const map = { [Qt.Key_Up]: "up", [Qt.Key_Down]: "down", [Qt.Key_Left]: "left", [Qt.Key_Right]: "right",
                          [Qt.Key_Return]: "confirm", [Qt.Key_Enter]: "confirm", [Qt.Key_Space]: "confirm",
                          [Qt.Key_Escape]: "back", [Qt.Key_Backspace]: "back",
                          [Qt.Key_PageUp]: "prev", [Qt.Key_PageDown]: "next", [Qt.Key_Home]: "home" }
            const name = map[event.key]
            if (name) { root.padInput(name); event.accepted = true }
        }
        scale: Math.min(root.width / width, root.height / height)
        anchors.centerIn: parent
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: ps.black }
                GradientStop { position: 0.55; color: ps.brand }
                GradientStop { position: 1; color: ps.deep }
            }
        }
        Canvas {
            id: backdropLines
            anchors.fill: parent
            Connections { target: root; function onThemeChanged() { backdropLines.requestPaint() } }
            onPaint: {
                const c = getContext("2d"); c.reset();
                for (let i = 0; i < 9; i++) {
                    c.strokeStyle = Qt.rgba(ps.lines.r, ps.lines.g, ps.lines.b, (ps.light ? 0.08 : 0.025) + i * 0.005);
                    c.lineWidth = 1; c.beginPath(); c.moveTo(400 + i * 30, 480);
                    c.bezierCurveTo(900, -160 + i * 25, 1170, 570, 1920, 70 + i * 25); c.stroke();
                }
            }
        }
        RowLayout {
            x: 48; y: 22; width: 1824; height: 56; spacing: 16
            HubText { text: root.t("Trophy collection", "Coleção de troféus"); color: ps.subtext; font.pixelSize: 19 }
            Item { Layout.fillWidth: true }
            Rectangle {
                Layout.preferredWidth: 52; Layout.preferredHeight: 52; radius: 26
                color: root.selectedTab === 6 ? ps.pressed : spotifyTap.hovered ? ps.hover : "transparent"
                border.color: root.selectedTab === 6 ? "#1ed760" : "transparent"; border.width: 2
                SpotifyMark { anchors.centerIn: parent; width: 34; height: 34 }
                Rectangle {   // something playing right now
                    visible: !!spotify.player.playing
                    width: 10; height: 10; radius: 5; color: "#1ed760"; border.color: ps.black; border.width: 2
                    anchors.right: parent.right; anchors.bottom: parent.bottom
                }
                HoverHandler { id: spotifyTap }
                TapHandler { onTapped: root.selectedTab = root.selectedTab === 6 ? 0 : 6 }
            }
            Repeater {
                model: root.lang === "pt" ? ["Início", "Jogos", "Troféus", "Estatísticas", "Platinas", "Aparelho"] : ["Overview", "Games", "Trophies", "Stats", "Platinums", "Device"]
                HubButton {
                    required property string modelData
                    required property int index
                    text: modelData; selected: root.selectedTab === index
                    onClicked: root.selectedTab = index
                }
            }
            // X1200 battery (hidden off the device: never simulated).
            Row {
                visible: battery.available
                spacing: 8
                Layout.alignment: Qt.AlignVCenter
                Item {
                    width: 38; height: 20; anchors.verticalCenter: parent.verticalCenter
                    Rectangle {
                        id: batteryBody
                        width: 34; height: 20; radius: 4; color: "transparent"
                        border.width: 2; border.color: battery.low ? "#ff5c5c" : ps.subtext
                        Rectangle {
                            x: 3; y: 3; height: parent.height - 6
                            width: Math.max(2, (parent.width - 6) * battery.percent / 100)
                            radius: 2
                            color: battery.low ? "#ff5c5c" : battery.charging ? "#3ddc84" : ps.text
                        }
                    }
                    Rectangle { x: 34; y: 6; width: 4; height: 8; radius: 1; color: batteryBody.border.color }
                }
                HubText {
                    anchors.verticalCenter: parent.verticalCenter
                    text: (battery.charging ? "⚡ " : "") + battery.percent + "%"
                    color: battery.low ? "#ff5c5c" : ps.subtext; font.pixelSize: 17
                }
            }
            Item { Layout.preferredWidth: 20 }
            Column {
                HubText {
                    anchors.right: parent.right; text: root.clockText; color: ps.text; font.pixelSize: 22
                    // Tap the clock to switch between 24 h and AM/PM.
                    TapHandler { onTapped: root.clock24 = !root.clock24 }
                }
                HubText { anchors.right: parent.right; visible: dashboard.lastUpdated !== ""; text: (dashboard.lastTrophyTime ? root.t("Last trophy ", "Último troféu ") + dashboard.lastTrophyTime + "  ·  " : "") + root.t("Updated ", "Atualizado ") + dashboard.lastUpdated; color: ps.muted; font.pixelSize: 13 }
            }
            Rectangle {
                Layout.preferredWidth: 252; Layout.preferredHeight: 42; radius: 18
                color: ps.hover; border.color: ps.line
                HubText { anchors.centerIn: parent; text: dashboard.live ? root.t("PSN · REAL SNAPSHOT", "PSN · DADOS REAIS") : dashboard.demo ? root.t("DEMO · SIMULATED DATA", "DEMO · DADOS SIMULADOS") : dashboard.busy ? root.t("CONNECTING…", "CONECTANDO…") : root.t("CONNECT PSN", "CONECTAR PSN"); color: ps.subtext; font.pixelSize: 16; font.letterSpacing: 1 }
                TapHandler { enabled: dashboard.native && !dashboard.busy; onTapped: loginDialog.open() }
            }
        }
        Rectangle {   // low battery warning (on battery, <= 10 %)
            z: 50
            visible: battery.low
            anchors.horizontalCenter: parent.horizontalCenter; y: 424
            width: lowText.implicitWidth + 40; height: 40; radius: 20
            color: "#cc3a0d0d"; border.color: "#ff5c5c"
            HubText {
                id: lowText; anchors.centerIn: parent; color: "#ffffff"; font.pixelSize: 17
                text: root.t("Low battery: ", "Bateria baixa: ") + battery.percent + "%  ·  " + root.t("connect the charger", "conecte o carregador")
            }
        }
        StackLayout {
            x: 48; y: 106; width: 1824; height: 300
            currentIndex: root.selectedTab
            RowLayout {
                spacing: 26
                ColumnLayout {
                    Layout.preferredWidth: 350; Layout.minimumWidth: 350; Layout.maximumWidth: 350
                    Layout.fillWidth: false; Layout.fillHeight: true; spacing: 10
                    Row {
                        spacing: 14
                        Rectangle {
                            width: 54; height: 54; radius: 27; color: ps.accent
                            HubText { anchors.centerIn: parent; visible: avatarImage.status !== Image.Ready; text: (profile.onlineId || "S").charAt(0).toUpperCase(); color: ps.text; font.pixelSize: 28 }
                            Image {
                                id: avatarImage
                                anchors.fill: parent; source: profile.avatarUrl || ""
                                asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 108; smooth: true
                                visible: false
                            }
                            Rectangle { id: avatarMask; anchors.fill: parent; radius: 27; visible: false; layer.enabled: true }
                            MultiEffect {
                                anchors.fill: parent; source: avatarImage; visible: avatarImage.status === Image.Ready
                                maskEnabled: true; maskSource: avatarMask
                            }
                        }
                        Column {
                            spacing: 5
                            HubText { text: root.t("YOUR PLAYER PROFILE", "SEU PERFIL DE JOGADOR"); color: ps.muted; font.pixelSize: 16; font.letterSpacing: 0.8 }
                            HubText { text: "PlayStation Network"; color: ps.subtext; font.pixelSize: 17 }
                        }
                    }
                    HubText { text: profile.onlineId; color: ps.text; font.pixelSize: 42; font.weight: Font.Normal; Layout.fillWidth: true; elide: Text.ElideRight }
                    HubText { text: root.t("LEVEL ", "NÍVEL ") + profile.level; color: ps.glow; font.pixelSize: 18; font.letterSpacing: 0.8 }
                    HubText { text: dashboard.busy ? root.t("Connecting to PSN…", "Conectando à PSN…") : dashboard.live ? root.t("Real account data · snapshot", "Dados reais da conta") : dashboard.demo ? root.t("Simulated account data", "Dados simulados") : root.t("PSN disconnected", "PSN desconectada"); color: ps.muted; font.pixelSize: 18 }
                    Item { Layout.fillHeight: true }
                    HubText { text: root.notice.name || root.t("Every trophy tells a story.", "Cada troféu conta uma história."); Layout.fillWidth: true; elide: Text.ElideRight; color: ps.text; font.pixelSize: 20; font.weight: Font.Normal }
                    HubText { text: root.notice.earnedTime ? root.notice.platform + " · " + root.notice.earnedTime : "PS3 / PS4 / PS5"; color: ps.subtext; font.pixelSize: 18 }
                }
                Repeater {
                    model: profile.trophies
                    Rectangle {
                        id: card
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true; Layout.fillHeight: true
                        radius: 22
                        color: cardMouse.containsMouse ? ps.cardHover : ps.card
                        border.color: index === 0 ? ps.focus : ps.line
                        border.width: index === 0 ? 2 : 1
                        scale: cardMouse.pressed ? 0.97 : 1
                        Behavior on color { ColorAnimation { duration: 180 } }
                        Behavior on scale { NumberAnimation { duration: 140 } }
                        MouseArea {
                            id: cardMouse
                            anchors.fill: parent; hoverEnabled: true
                            onClicked: { if (card.index === 0) root.celebration = true }
                        }
                        Column {
                            anchors.centerIn: parent; spacing: 8
                            Trophy { anchors.horizontalCenter: parent.horizontalCenter; tint: root.tierColor(String(card.modelData.label).toLowerCase()); width: 70; height: 70 }
                            HubText { anchors.horizontalCenter: parent.horizontalCenter; text: card.modelData.count; color: ps.text; font.pixelSize: 64; font.weight: Font.Normal }
                            HubText { anchors.horizontalCenter: parent.horizontalCenter; text: root.lang === "pt" ? ({ PLATINUM: "PLATINA", GOLD: "OURO", SILVER: "PRATA", BRONZE: "BRONZE" })[card.modelData.label] || card.modelData.label : card.modelData.label; color: root.tierColor(String(card.modelData.label).toLowerCase()); font.pixelSize: 17; font.letterSpacing: 1.2 }
                            HubText { anchors.horizontalCenter: parent.horizontalCenter; text: card.index === 0 ? root.t("The ultimate achievement", "A conquista máxima") : root.t("Trophies earned", "Troféus conquistados"); color: ps.muted; font.pixelSize: 16 }
                        }
                    }
                }
            }
            RowLayout {
                spacing: 20
                HubText {
                    visible: profile.games.length === 0
                    text: dashboard.busy ? root.t("Loading your games…", "Carregando seus jogos…") : root.t("Connect PSN to load your games.", "Conecte a PSN para carregar seus jogos.")
                    color: ps.subtext; font.pixelSize: 28
                    Layout.fillWidth: true
                }
                Repeater {
                    model: profile.games
                    Rectangle {
                        id: recentCard
                        required property var modelData
                        required property int index
                        readonly property var game: root.findGame("", "", modelData.title)
                        Layout.fillWidth: true; Layout.fillHeight: true
                        radius: 22; clip: true
                        color: recentMouse.containsMouse ? ps.cardHover : ps.card
                        border.color: recentMouse.containsMouse ? ps.focus : ps.line; border.width: recentMouse.containsMouse ? 2 : 1
                        scale: recentMouse.pressed ? 0.98 : 1
                        Behavior on scale { NumberAnimation { duration: 140 } }
                        Image {
                            id: recentArt
                            anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom; width: parent.height
                            source: recentCard.game ? recentCard.game.iconUrl || "" : ""
                            asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 300; opacity: 0.85
                        }
                        Rectangle {
                            anchors.fill: recentArt; visible: recentArt.status === Image.Ready
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0; color: ps.dialog }
                                GradientStop { position: 0.55; color: Qt.rgba(ps.dialog.r, ps.dialog.g, ps.dialog.b, 0.35) }
                                GradientStop { position: 1; color: "transparent" }
                            }
                        }
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 28; spacing: 14
                            HubText { text: dashboard.live ? root.t("PSN  /  YOUR COLLECTION", "PSN  /  SUA COLEÇÃO") : root.t("DEMO COLLECTION", "COLEÇÃO DEMO"); color: ps.muted; font.pixelSize: 16; font.letterSpacing: 0.8 }
                            HubText { text: recentCard.modelData.title; color: ps.text; font.pixelSize: 30; font.weight: Font.Normal; Layout.fillWidth: true; elide: Text.ElideRight }
                            Item { Layout.fillHeight: true }
                            HubText { text: recentCard.modelData.progress + "%"; color: ps.text; font.pixelSize: 40; font.weight: Font.Normal }
                            Rectangle {
                                Layout.fillWidth: true; height: 4; radius: 2; color: ps.line
                                Rectangle { width: parent.width * recentCard.modelData.progress / 100; height: 4; radius: 2; color: ps.accent }
                            }
                            HubText {
                                text: (dashboard.live ? root.t("Overall trophy completion", "Progresso de troféus") : root.t("Overall trophy completion · simulated", "Progresso de troféus · simulado"))
                                      + (recentCard.game ? root.t("  ·  tap for trophies ›", "  ·  toque para ver os troféus ›") : "")
                                color: ps.muted; font.pixelSize: 17
                            }
                        }
                        MouseArea {
                            id: recentMouse
                            anchors.fill: parent; hoverEnabled: true
                            cursorShape: recentCard.game ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: { root.gameIndex = recentCard.index; root.showTrophies("", "", recentCard.modelData.title) }
                        }
                    }
                }
            }
            // Trophy library: every game on the left, every trophy of the selected game on the right.
            RowLayout {
                spacing: 20
                Rectangle {
                    Layout.preferredWidth: 600; Layout.fillHeight: true
                    radius: 22; color: ps.card; border.color: ps.line; clip: true
                    HubText {
                        anchors.centerIn: parent; visible: gameList.count === 0
                        text: dashboard.live || dashboard.busy ? root.t("Loading your games…", "Carregando seus jogos…") : root.t("Connect PSN to load your games.", "Conecte a PSN para carregar seus jogos.")
                        color: ps.subtext; font.pixelSize: 20
                    }
                    ListView {
                        id: gameList
                        anchors.fill: parent; anchors.margins: 10
                        model: dashboard.library; spacing: 6; clip: true
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                        header: HubText {
                            visible: gameList.count > 0; height: visible ? 30 : 0; leftPadding: 10
                            text: dashboard.library.length + (dashboard.libraryTotal > dashboard.library.length ? " / " + dashboard.libraryTotal : "") + root.t(" GAMES", " JOGOS")
                            color: ps.muted; font.pixelSize: 14; font.letterSpacing: 1.2
                        }
                        delegate: Rectangle {
                            id: gameRow
                            required property var modelData
                            readonly property bool current: root.selectedGame !== null && root.selectedGame.id === modelData.id
                            width: gameList.width - 12; height: 64; radius: 14
                            color: current ? ps.pressed : gameMouse.containsMouse ? ps.hover : "transparent"
                            border.color: current ? ps.focus : "transparent"; border.width: current ? 2 : 0
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 14; spacing: 14
                                Rectangle {
                                    Layout.preferredWidth: 48; Layout.preferredHeight: 48; radius: 8; color: ps.deep; clip: true
                                    Image { anchors.fill: parent; source: gameRow.modelData.iconUrl || ""; asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 96 }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 2
                                    HubText { Layout.fillWidth: true; elide: Text.ElideRight; text: gameRow.modelData.name; color: ps.text; font.pixelSize: 19 }
                                    HubText {
                                        readonly property var e: gameRow.modelData.earned || ({})
                                        text: gameRow.modelData.platform + "   ·   " + (e.platinum || 0) + " P   " + (e.gold || 0) + " G   " + (e.silver || 0) + " S   " + (e.bronze || 0) + " B"
                                        color: ps.muted; font.pixelSize: 14
                                    }
                                }
                                Trophy {
                                    visible: ((gameRow.modelData.earned || {}).platinum || 0) > 0
                                    Layout.preferredWidth: 30; Layout.preferredHeight: 30; tint: ps.platinum
                                }
                                HubText { text: gameRow.modelData.progress + "%"; color: ((gameRow.modelData.earned || {}).platinum || 0) > 0 ? ps.platinum : ps.subtext; font.pixelSize: 22 }
                            }
                            MouseArea { id: gameMouse; anchors.fill: parent; hoverEnabled: true; onClicked: root.openGame(gameRow.modelData) }
                        }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    radius: 22; color: ps.card; border.color: ps.line; clip: true
                    readonly property var shown: dashboard.trophies.filter(t => root.trophyFilter === 0 || (root.trophyFilter === 1) === t.earned)
                    id: trophyPanel
                    RowLayout {
                        id: trophyHeader
                        x: 22; y: 12; width: parent.width - 44; height: 48; spacing: 12
                        HubText {
                            Layout.fillWidth: true; elide: Text.ElideRight
                            text: root.selectedGame ? root.selectedGame.name : root.t("Select a game", "Escolha um jogo")
                            color: ps.text; font.pixelSize: 24
                        }
                        HubText {
                            visible: dashboard.trophies.length > 0
                            text: dashboard.trophies.filter(t => t.earned).length + " / " + dashboard.trophies.length
                            color: ps.subtext; font.pixelSize: 18
                        }
                        Repeater {
                            model: root.lang === "pt" ? ["Todos", "Obtidos", "Faltam"] : ["All", "Earned", "Locked"]
                            HubButton {
                                required property string modelData
                                required property int index
                                implicitHeight: 40; implicitWidth: 104
                                text: modelData; selected: root.trophyFilter === index
                                onClicked: root.trophyFilter = index
                            }
                        }
                    }
                    HubText {
                        anchors.centerIn: parent; anchors.verticalCenterOffset: 20
                        visible: trophyList.count === 0
                        text: dashboard.trophiesLoading ? root.t("Loading trophies…", "Carregando troféus…") : dashboard.trophiesError
                              ? dashboard.trophiesError : root.selectedGame ? root.t("No trophies in this filter.", "Nenhum troféu neste filtro.") : root.t("Choose a game on the left to see all of its trophies.", "Escolha um jogo à esquerda para ver todos os troféus.")
                        color: ps.subtext; font.pixelSize: 19
                    }
                    ListView {
                        id: trophyList
                        x: 12; y: 66; width: parent.width - 24; height: parent.height - 76
                        model: trophyPanel.shown; spacing: 6; clip: true
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                        delegate: Rectangle {
                            id: trophyRow
                            required property var modelData
                            width: trophyList.width - 12; height: 62; radius: 12
                            color: modelData.earned ? ps.hover : "transparent"
                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 16; spacing: 14
                                Item {
                                    Layout.preferredWidth: 48; Layout.preferredHeight: 48
                                    opacity: trophyRow.modelData.earned ? 1 : 0.4
                                    Image { id: tIcon; anchors.fill: parent; source: trophyRow.modelData.iconUrl || ""; asynchronous: true; fillMode: Image.PreserveAspectFit; sourceSize.width: 96 }
                                    Trophy { anchors.fill: parent; visible: tIcon.status !== Image.Ready; tint: root.tierColor(trophyRow.modelData.type) }
                                }
                                Rectangle { Layout.preferredWidth: 10; Layout.preferredHeight: 10; radius: 5; color: root.tierColor(trophyRow.modelData.type) }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 2
                                    HubText { Layout.fillWidth: true; elide: Text.ElideRight; text: trophyRow.modelData.name; color: trophyRow.modelData.earned ? ps.text : ps.subtext; font.pixelSize: 18 }
                                    HubText { Layout.fillWidth: true; elide: Text.ElideRight; text: trophyRow.modelData.detail || ""; color: ps.muted; font.pixelSize: 14 }
                                }
                                ColumnLayout {
                                    spacing: 2
                                    HubText {
                                        Layout.alignment: Qt.AlignRight
                                        text: trophyRow.modelData.earned ? (trophyRow.modelData.earnedTime || root.t("Earned", "Obtido")) : root.t("Locked", "Bloqueado")
                                        color: trophyRow.modelData.earned ? ps.glow : ps.muted; font.pixelSize: 15
                                    }
                                    HubText {
                                        Layout.alignment: Qt.AlignRight
                                        visible: trophyRow.modelData.rate >= 0
                                        text: Number(trophyRow.modelData.rate).toFixed(1) + root.t("% of players", "% dos jogadores")
                                        color: ps.muted; font.pixelSize: 13
                                    }
                                }
                            }
                        }
                    }
                }
            }
            // Trophy-site style statistics in horizontally scrolling cards (touch friendly).
            Item {
                HubText {
                    anchors.centerIn: parent; visible: !(root.stats.games > 0)
                    text: dashboard.busy ? root.t("Loading your statistics…", "Carregando suas estatísticas…") : root.t("Connect PSN to see your statistics.", "Conecte a PSN para ver suas estatísticas.")
                    color: ps.subtext; font.pixelSize: 28
                }
                Flickable {
                    id: statsFlick
                    anchors.fill: parent; visible: root.stats.games > 0
                    contentWidth: statsRow.width; contentHeight: height
                    flickableDirection: Flickable.HorizontalFlick; clip: true; boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }
                    Row {
                        id: statsRow
                        height: statsFlick.height - 12; spacing: 16

                        // 1. Overview tiles
                        StatCard {
                            width: 620; title: root.t("OVERVIEW", "RESUMO")
                            Grid {
                                columns: 3; columnSpacing: 30; rowSpacing: 14
                                Repeater {
                                    model: [
                                        [Number(root.stats.points || 0).toLocaleString(Qt.locale(), "f", 0), root.t("Trophy points", "Pontos de troféu")],
                                        [(root.stats.completion || 0) + "%", root.t("Completion", "Conclusão")],
                                        [root.stats.earned || 0, root.t("Trophies earned", "Troféus obtidos")],
                                        [root.stats.games || 0, root.t("Games played", "Jogos jogados")],
                                        [root.stats.completed || 0, root.t("Games at 100%", "Jogos em 100%")],
                                        [root.stats.platinumGames || 0, root.t("Platinums", "Platinas")],
                                        [(root.stats.defined || 0) - (root.stats.earned || 0), root.t("Unearned trophies", "Troféus faltando")],
                                        [(root.stats.averageProgress || 0) + "%", root.t("Avg. game completion", "Média por jogo")],
                                        [root.stats.level || "—", root.t("Level", "Nível")]
                                    ]
                                    Column {
                                        required property var modelData
                                        width: 170
                                        HubText { text: modelData[0]; color: ps.text; font.pixelSize: 30 }
                                        HubText { text: modelData[1]; color: ps.muted; font.pixelSize: 14 }
                                    }
                                }
                            }
                        }

                        // 2. Trophy types and rarity
                        StatCard {
                            width: 470; title: root.t("RARITY  ·  avg. ", "RARIDADE  ·  média ") + (root.deep.averageRarity >= 0 ? root.deep.averageRarity + "%" : "—")
                            Column {
                                spacing: 16
                                Row {
                                    spacing: 26
                                    Repeater {
                                        model: ["platinum", "gold", "silver", "bronze"]
                                        Row {
                                            required property string modelData
                                            spacing: 6
                                            Trophy { width: 30; height: 30; tint: root.tierColor(modelData) }
                                            HubText { anchors.verticalCenter: parent.verticalCenter; text: (root.stats.earnedByType || {})[modelData] || 0; color: ps.text; font.pixelSize: 22 }
                                        }
                                    }
                                }
                                Grid {
                                    columns: 2; columnSpacing: 40; rowSpacing: 10
                                    Repeater {
                                        model: [["ultraRare", root.t("Ultra rare", "Ultra raro")], ["veryRare", root.t("Very rare", "Muito raro")], ["rare", root.t("Rare", "Raro")], ["common", root.t("Common", "Comum")]]
                                        Column {
                                            required property var modelData
                                            width: 170
                                            HubText { text: root.deep.rarity ? (root.deep.rarity[modelData[0]] || 0) : "…"; color: ps.text; font.pixelSize: 28 }
                                            HubText { text: modelData[1]; color: ps.muted; font.pixelSize: 14 }
                                        }
                                    }
                                }
                            }
                        }

                        // 3. Trophies per month (single series, value on hover)
                        StatCard {
                            id: monthCard
                            width: 760
                            readonly property var years: root.deep.years || []
                            readonly property var yearEntry: root.statsYear < 0 ? null : years.find(y => y.year === root.statsYear) || null
                            readonly property var monthNames: root.lang === "pt" ? ["Jan", "Fev", "Mar", "Abr", "Mai", "Jun", "Jul", "Ago", "Set", "Out", "Nov", "Dez"] : ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"]
                            title: root.t("TROPHIES PER MONTH  ·  ", "TROFÉUS POR MÊS  ·  ") + (yearEntry ? yearEntry.total + root.t(" in ", " em ") + yearEntry.year
                                   : root.deep.thisYear !== undefined ? root.deep.thisYear + root.t(" this year", " este ano") : "…")
                            readonly property var months: yearEntry ? yearEntry.months.map((c, i) => ({ label: monthNames[i], count: c })) : (root.deep.months || [])
                            readonly property int peak: Math.max(1, ...months.map(m => m.count))
                            property int hovered: -1
                            ListView {
                                id: yearPicker
                                x: 300; y: -42; width: parent.width - 300; height: 30
                                orientation: ListView.Horizontal; spacing: 4; clip: true; layoutDirection: Qt.RightToLeft
                                model: [-1].concat(monthCard.years.map(y => y.year).reverse())
                                delegate: Rectangle {
                                    required property var modelData
                                    width: yearLabel.implicitWidth + 18; height: 28; radius: 14
                                    color: root.statsYear === modelData ? ps.focus : "transparent"
                                    border.color: ps.line
                                    HubText {
                                        id: yearLabel; anchors.centerIn: parent
                                        text: modelData < 0 ? root.t("12 mo", "12 m") : modelData
                                        color: root.statsYear === modelData ? ps.onFocus : ps.subtext; font.pixelSize: 13
                                    }
                                    TapHandler { onTapped: { root.statsYear = modelData; monthCard.hovered = -1 } }
                                }
                            }
                            Item {
                                width: 600; height: 200
                                HubText { visible: monthCard.months.length === 0; anchors.centerIn: parent; text: root.t("Analysing your games…", "Analisando seus jogos…"); color: ps.muted; font.pixelSize: 16 }
                                Rectangle { y: 170; width: parent.width; height: 1; color: ps.line }
                                Repeater {
                                    model: monthCard.months
                                    Item {
                                        required property var modelData
                                        required property int index
                                        x: index * 50; width: 50; height: 200
                                        Rectangle {
                                            x: 12; width: 26; radius: 4
                                            height: Math.max(modelData.count > 0 ? 3 : 0, 150 * modelData.count / monthCard.peak)
                                            y: 170 - height
                                            color: monthCard.hovered === index ? ps.glow : ps.accent
                                        }
                                        HubText {
                                            anchors.horizontalCenter: parent.horizontalCenter; y: 176
                                            text: monthCard.yearEntry ? modelData.label : modelData.label.slice(0, 2); color: ps.muted; font.pixelSize: 12
                                        }
                                        HubText {
                                            // Value label only for the hovered or peak month.
                                            visible: monthCard.hovered === index || (monthCard.hovered < 0 && modelData.count === monthCard.peak && modelData.count > 0)
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            y: 170 - Math.max(3, 150 * modelData.count / monthCard.peak) - 22
                                            text: modelData.count; color: ps.text; font.pixelSize: 15
                                        }
                                        MouseArea {
                                            anchors.fill: parent; hoverEnabled: true
                                            onEntered: monthCard.hovered = index; onExited: monthCard.hovered = -1
                                            onPressed: monthCard.hovered = index
                                        }
                                    }
                                }
                            }
                        }

                        // 3b. Trophies per year (every year since the first trophy)
                        StatCard {
                            id: yearCard
                            readonly property var years: root.deep.years || []
                            readonly property int peak: Math.max(1, ...years.map(y => y.total))
                            property int hovered: -1
                            width: Math.max(360, years.length * 58 + 60)
                            title: root.t("TROPHIES PER YEAR", "TROFÉUS POR ANO") + (years.length ? "  ·  " + years.length + root.t(" years", " anos") : "")
                            Item {
                                width: parent.width; height: 200
                                HubText { visible: yearCard.years.length === 0; anchors.centerIn: parent; text: root.t("Analysing your games…", "Analisando seus jogos…"); color: ps.muted; font.pixelSize: 16 }
                                Rectangle { y: 170; width: parent.width; height: 1; color: ps.line }
                                Repeater {
                                    model: yearCard.years
                                    Item {
                                        required property var modelData
                                        required property int index
                                        x: index * 58; width: 58; height: 200
                                        Rectangle {
                                            x: 14; width: 30; radius: 4
                                            height: Math.max(modelData.total > 0 ? 3 : 0, 140 * modelData.total / yearCard.peak)
                                            y: 170 - height
                                            color: yearCard.hovered === index || root.statsYear === modelData.year ? ps.glow : ps.accent
                                        }
                                        HubText { anchors.horizontalCenter: parent.horizontalCenter; y: 176; text: "'" + String(modelData.year).slice(2); color: ps.muted; font.pixelSize: 12 }
                                        HubText {
                                            visible: yearCard.hovered === index || (yearCard.hovered < 0 && modelData.total === yearCard.peak && modelData.total > 0)
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            y: 170 - Math.max(3, 140 * modelData.total / yearCard.peak) - 22
                                            text: modelData.total; color: ps.text; font.pixelSize: 15
                                        }
                                        MouseArea {
                                            anchors.fill: parent; hoverEnabled: true
                                            onEntered: yearCard.hovered = index; onExited: yearCard.hovered = -1
                                            // Tap a year to see its months in the card beside it.
                                            onClicked: root.statsYear = modelData.year
                                        }
                                    }
                                }
                            }
                        }

                        // 4. Highlights
                        StatCard {
                            width: 760; title: root.deep.complete ? root.t("HIGHLIGHTS", "DESTAQUES") : root.t("HIGHLIGHTS  ·  available after analysing all games", "DESTAQUES  ·  disponível após analisar todos os jogos")
                            Column {
                                spacing: 7
                                Repeater {
                                    model: [
                                        [root.t("First trophy", "Primeiro troféu"), root.describe(root.deep.firstTrophy), root.deep.complete && root.deep.firstTrophy ? root.deep.firstTrophy.game : ""],
                                        [root.t("First platinum", "Primeira platina"), root.describe(root.deep.firstPlatinum), root.deep.complete && root.deep.firstPlatinum ? root.deep.firstPlatinum.game : ""],
                                        [root.t("Latest platinum", "Última platina"), root.describe(root.deep.latestPlatinum), root.deep.complete && root.deep.latestPlatinum ? root.deep.latestPlatinum.game : ""],
                                        [root.t("Rarest platinum", "Platina mais rara"), root.describe(root.deep.rarestPlatinum, true), root.deep.complete && root.deep.rarestPlatinum ? root.deep.rarestPlatinum.game : ""],
                                        [root.t("Fastest platinum", "Platina mais rápida"), !root.deep.complete ? "…" : root.deep.fastestPlatinum ? root.deep.fastestPlatinum.game + "  ·  " + root.duration(root.deep.fastestPlatinum.hours) : "—", root.deep.complete && root.deep.fastestPlatinum ? root.deep.fastestPlatinum.game : ""],
                                        [root.t("Best day", "Melhor dia"), root.deep.complete && root.deep.bestDay ? root.deep.bestDay.count + root.t(" trophies  ·  ", " troféus  ·  ") + root.formatDate(root.deep.bestDay.date) : "…"],
                                        [root.t("Streak", "Sequência"), root.deep.complete ? root.deep.currentStreak + root.t(" days now  ·  best ", " dias agora  ·  recorde ") + root.deep.longestStreak + root.t(" days", " dias") : "…"],
                                        [root.t("Average", "Média"), root.deep.complete ? root.deep.perDay + root.t(" trophies/day  ·  ", " troféus/dia  ·  ") + root.deep.daysActive + root.t(" active days", " dias ativos") : "…"]
                                    ]
                                    Row {
                                        required property var modelData
                                        spacing: 8
                                        HubText { width: 150; text: modelData[0]; color: ps.muted; font.pixelSize: 15 }
                                        Rectangle {
                                            width: 20; height: 20; radius: 4; color: ps.deep; clip: true
                                            readonly property var g: modelData[2] ? root.findGame("", "", modelData[2]) : null
                                            visible: !!g
                                            Image { anchors.fill: parent; source: parent.g ? parent.g.iconUrl || "" : ""; asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 40 }
                                        }
                                        HubText { width: 530; elide: Text.ElideRight; text: modelData[1]; color: ps.text; font.pixelSize: 16 }
                                    }
                                }
                            }
                        }

                        // 5. Rarest trophies, with name and description
                        StatCard {
                            width: 760; title: root.t("RAREST TROPHIES", "TROFÉUS MAIS RAROS")
                            Column {
                                spacing: 6
                                HubText { visible: !root.deep.complete; text: root.t("Analysing your games…", "Analisando seus jogos…"); color: ps.muted; font.pixelSize: 16 }
                                Repeater {
                                    model: root.deep.complete ? (root.deep.rarest || []) : []
                                    Row {
                                        required property var modelData
                                        spacing: 12; height: 40
                                        Item {
                                            width: 36; height: 36
                                            Image { id: rareIcon; anchors.fill: parent; source: modelData.iconUrl || ""; asynchronous: true; fillMode: Image.PreserveAspectFit; sourceSize.width: 72 }
                                            Trophy { anchors.fill: parent; visible: rareIcon.status !== Image.Ready; tint: root.tierColor(modelData.type) }
                                        }
                                        HubText { width: 62; anchors.verticalCenter: parent.verticalCenter; text: Number(modelData.rate).toFixed(1) + "%"; color: ps.text; font.pixelSize: 17 }
                                        Column {
                                            width: 600; anchors.verticalCenter: parent.verticalCenter
                                            HubText {
                                                width: parent.width; elide: Text.ElideRight
                                                text: (modelData.name || modelData.type) + "  ·  " + modelData.game; color: ps.text; font.pixelSize: 15
                                            }
                                            HubText { width: parent.width; elide: Text.ElideRight; text: modelData.detail || ""; color: ps.muted; font.pixelSize: 13 }
                                        }
                                    }
                                }
                            }
                        }

                        // 6. Platforms
                        StatCard {
                            width: 460; title: root.t("PLATFORMS  ·  closest platinum: ", "PLATAFORMAS  ·  platina mais próxima: ") + (root.stats.closest && root.stats.closest.name ? root.stats.closest.progress + "%" : "—")
                            Column {
                                spacing: 14
                                Repeater {
                                    model: ["PS5", "PS4", "PS3"]
                                    Column {
                                        required property string modelData
                                        readonly property var p: (root.stats.platforms || {})[modelData] || ({ games: 0, trophies: 0 })
                                        spacing: 4
                                        HubText { text: modelData + "   " + p.trophies + root.t(" trophies  ·  ", " troféus  ·  ") + p.games + root.t(" games", " jogos"); color: ps.text; font.pixelSize: 16 }
                                        Rectangle {
                                            width: 410; height: 6; radius: 3; color: ps.line
                                            Rectangle { width: parent.width * (root.stats.earned ? p.trophies / root.stats.earned : 0); height: 6; radius: 3; color: ps.accent }
                                        }
                                    }
                                }
                                HubText { width: 410; elide: Text.ElideRight; text: root.stats.closest && root.stats.closest.name ? root.t("Next: ", "Próxima: ") + root.stats.closest.name : ""; color: ps.muted; font.pixelSize: 14 }
                            }
                        }
                    }
                }
                HubText {
                    anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.bottomMargin: -22
                    visible: root.deep.total > 0 && root.deep.scanned < root.deep.total
                    text: root.t("Analysing games ", "Analisando jogos ") + root.deep.scanned + " / " + root.deep.total + root.t(" (saved for next time)", " (salvo para a próxima vez)")
                    color: ps.glow; font.pixelSize: 14
                }
            }
            // Platinum plan: live PowerPyx roadmaps ranked by taste (owner roadmap only adds tips).
            RowLayout {
                spacing: 16
                StatCard {
                    Layout.preferredWidth: 420; Layout.fillHeight: true
                    title: root.t("FINISH WHAT YOU STARTED", "TERMINE O QUE COMEÇOU")
                    Column {
                        spacing: 6
                        HubText { visible: !(dashboard.plan.finish && dashboard.plan.finish.length); text: dashboard.live || dashboard.demo ? root.t("No game above 50% without platinum.", "Nenhum jogo acima de 50% sem platina.") : root.t("Connect PSN.", "Conecte a PSN."); color: ps.muted; font.pixelSize: 15 }
                        Repeater {
                            model: (dashboard.plan.finish || []).slice(0, 5)
                            Rectangle {
                                id: finishRow
                                required property var modelData
                                width: 376; height: 38; radius: 10
                                color: finishMouse.containsMouse ? ps.hover : "transparent"
                                Rectangle {
                                    id: finishIcon
                                    width: 32; height: 32; radius: 6; y: 3; color: ps.deep; clip: true
                                    Image { anchors.fill: parent; source: finishRow.modelData.iconUrl || ""; asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 64 }
                                }
                                HubText { x: 42; y: 2; width: 270; elide: Text.ElideRight; text: finishRow.modelData.name; color: ps.text; font.pixelSize: 16 }
                                HubText { x: 312; y: 2; width: 60; horizontalAlignment: Text.AlignRight; text: finishRow.modelData.progress + "%"; color: ps.glow; font.pixelSize: 16 }
                                Rectangle {
                                    x: 42; y: 28; width: 330; height: 4; radius: 2; color: ps.line
                                    Rectangle { width: parent.width * finishRow.modelData.progress / 100; height: 4; radius: 2; color: ps.accent }
                                }
                                MouseArea { id: finishMouse; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.showTrophies(finishRow.modelData.id, finishRow.modelData.platform, finishRow.modelData.name) }
                            }
                        }
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true; Layout.fillHeight: true; spacing: 10
                    RowLayout {
                        Layout.fillWidth: true; spacing: 6
                        Repeater {
                            model: root.planFilters.length
                            HubButton {
                                required property int index
                                implicitHeight: 40; implicitWidth: Math.max(110, contentItem.implicitWidth + 32)
                                text: root.t(root.planFilters[index][0][0], root.planFilters[index][0][1]); selected: root.planFilter === index
                                onClicked: { root.planFilter = index; root.planPage = 0; planList.positionViewAtBeginning() }
                            }
                        }
                        HubButton {
                            implicitHeight: 40; implicitWidth: Math.max(150, contentItem.implicitWidth + 32)
                            enabled: root.planPages > 1
                            text: root.t("Other games", "Outros jogos") + (root.planPages > 1 ? "  " + (root.planPage % root.planPages + 1) + "/" + root.planPages : "")
                            onClicked: { root.planPage = (root.planPage + 1) % root.planPages; planList.positionViewAtBeginning() }
                        }
                        Item { Layout.fillWidth: true }
                        HubText {
                            text: dashboard.demo ? root.t("Demo · simulated suggestions", "Demo · sugestões simuladas")
                                  : (dashboard.plan.guideCount || 0) + root.t(" PowerPyx guides  ·  ", " guias PowerPyx  ·  ") + (dashboard.plan.done || 0) + root.t(" already platinumed (hidden)", " já platinados (ocultos)")
                            color: ps.muted; font.pixelSize: 14
                        }
                    }
                    HubText {
                        visible: planList.count === 0; Layout.fillWidth: true; Layout.fillHeight: true
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        text: dashboard.plan.items ? root.t("Nothing in this filter.", "Nada neste filtro.") : dashboard.live ? root.t("Reading suggestions from the web…", "Buscando sugestões na internet…") : root.t("Connect PSN to see suggestions.", "Conecte a PSN para ver sugestões.")
                        color: ps.subtext; font.pixelSize: 20
                    }
                    ListView {
                        id: planList
                        visible: count > 0
                        Layout.fillWidth: true; Layout.fillHeight: true
                        orientation: ListView.Horizontal; spacing: 14; clip: true
                        model: root.planItems
                        ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }
                        delegate: Rectangle {
                            id: planCard
                            required property var modelData
                            readonly property bool owned: !!modelData.titleId
                            width: 380; height: planList.height - 12
                            radius: 20; clip: true
                            color: planMouse.containsMouse ? ps.cardHover : ps.card
                            border.color: planMouse.containsMouse ? ps.focus : modelData.status === "started" ? ps.glow : ps.line
                            border.width: planMouse.containsMouse ? 2 : 1
                            scale: planMouse.pressed ? 0.98 : 1
                            Behavior on scale { NumberAnimation { duration: 140 } }
                            // Cover art banner (PowerPyx guide image, or the PSN game icon).
                            Rectangle {
                                id: banner
                                width: parent.width; height: 92; color: ps.deep; radius: 20
                                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 20; color: ps.deep }
                                Image {
                                    id: cover
                                    anchors.fill: parent; source: planCard.modelData.image || ""
                                    asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 760
                                    visible: false
                                }
                                Rectangle { id: coverMask; anchors.fill: parent; radius: 20; visible: false; layer.enabled: true
                                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 20 } }
                                MultiEffect { anchors.fill: parent; source: cover; visible: cover.status === Image.Ready; maskEnabled: true; maskSource: coverMask }
                                Trophy { anchors.centerIn: parent; visible: cover.status !== Image.Ready; tint: ps.platinum; width: 48; height: 48; opacity: 0.6 }
                                Rectangle {
                                    anchors.fill: parent
                                    gradient: Gradient {
                                        GradientStop { position: 0.35; color: "transparent" }
                                        GradientStop { position: 1; color: Qt.rgba(0, 0, 0, 0.75) }
                                    }
                                }
                                HubText {
                                    x: 14; anchors.bottom: parent.bottom; anchors.bottomMargin: 8
                                    text: (planCard.modelData.source === "powerpyx" ? root.t("WEB · POWERPYX", "WEB · POWERPYX") : "DEMO")
                                          + (planCard.modelData.status === "started" ? root.t("  ·  STARTED ", "  ·  JÁ COMEÇOU ") + planCard.modelData.progress + "%" : "")
                                    color: "#ffffff"; font.pixelSize: 12; font.letterSpacing: 1.1; font.weight: Font.Normal
                                }
                            }
                            Column {
                                x: 16; y: 100; width: parent.width - 32; spacing: 5
                                HubText { width: parent.width; elide: Text.ElideRight; text: planCard.modelData.name; color: ps.text; font.pixelSize: 20 }
                                HubText {
                                    width: parent.width; elide: Text.ElideRight
                                    text: [planCard.modelData.time, planCard.modelData.difficulty ? root.t("difficulty ", "dificuldade ") + planCard.modelData.difficulty : ""].filter(Boolean).join("  ·  ")
                                    color: ps.subtext; font.pixelSize: 15
                                }
                                HubText {
                                    width: parent.width; elide: Text.ElideRight
                                    text: (planCard.modelData.needsOnline ? root.t("Online trophies: ", "Troféus online: ") + planCard.modelData.online : root.t("No online", "Sem online"))
                                          + (planCard.modelData.missable && planCard.modelData.missable !== "0" ? root.t("  ·  missable: ", "  ·  perdíveis: ") + planCard.modelData.missable : "")
                                    color: planCard.modelData.needsOnline ? ps.gold : ps.muted; font.pixelSize: 13
                                }
                                Repeater {
                                    model: (planCard.modelData.why || []).filter(w => typeof w === "object").slice(0, 2)
                                    HubText { required property var modelData; width: planCard.width - 32; elide: Text.ElideRight; text: "• " + root.reason(modelData); color: ps.text; font.pixelSize: 13 }
                                }
                            }
                            MouseArea {
                                id: planMouse
                                anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                // Owned game: its trophy list. Not owned yet: the guide on PowerPyx.
                                onClicked: { if (!(planCard.owned && root.showTrophies(planCard.modelData.titleId, planCard.modelData.platform, planCard.modelData.name)) && planCard.modelData.link) device.openGuide(planCard.modelData.link) }
                            }
                            HubText {
                                anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 14
                                visible: planCard.owned || !!planCard.modelData.link
                                text: planCard.owned ? root.t("Trophies ›", "Troféus ›") : root.t("Read guide ›", "Ler guia ›")
                                color: ps.glow; font.pixelSize: 14
                            }
                            HubText {
                                anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 14; anchors.rightMargin: 110
                                visible: planCard.owned && !!planCard.modelData.link
                                text: root.t("Guide ›", "Guia ›"); color: ps.muted; font.pixelSize: 14
                                TapHandler { onTapped: device.openGuide(planCard.modelData.link) }
                            }
                        }
                    }
                }
            }
            RowLayout {
                spacing: 16
                Timer { interval: 5000; repeat: true; running: root.selectedTab === 5; triggeredOnStart: true; onTriggered: device.refreshInfo() }
                StatCard {
                    Layout.preferredWidth: 640; Layout.fillHeight: true
                    title: root.t("SYSTEM", "SISTEMA")
                    Grid {
                        columns: 3; columnSpacing: 14; rowSpacing: 8
                        Repeater {
                            model: [
                                [root.t("Version", "Versão"), "PSNHub " + (device.info.appVersion || "—")],
                                [root.t("Device", "Aparelho"), dashboard.demo ? "demo-device" : device.info.model !== "—" ? device.info.model : device.info.host],
                                [root.t("System", "Sistema"), device.info.os],
                                ["Kernel", device.info.kernel + "  ·  " + device.info.arch],
                                [root.t("Memory", "Memória"), device.info.memory],
                                [root.t("Storage free", "Armazenamento livre"), device.info.storage],
                                [root.t("Temperature", "Temperatura"), device.info.temperature],
                                [root.t("Uptime", "Ligado há"), device.info.uptime],
                                ["Qt  ·  " + root.t("build", "compilação"), device.info.qt + "  ·  " + device.info.build],
                                [root.t("Battery", "Bateria"), battery.available ? battery.percent + "%  ·  " + battery.voltage.toFixed(2) + " V  ·  " + (battery.charging ? root.t("charging", "carregando") : root.t("on battery", "na bateria")) : root.t("not detected", "não detectada")],
                                ["ESP32-S3", (handheld.connected ? root.t("controller connected", "controle conectado") : root.t("not connected", "não conectado")) + (dashboard.devicePayload ? "  ·  " + root.t("payload ", "dados ") + dashboard.devicePayload.length + " bytes" : "")]
                            ]
                            HubText {
                                required property var modelData
                                required property int index
                                width: 186; elide: Text.ElideRight
                                text: modelData[0] + "\n" + (modelData[1] || "—")
                                color: ps.text; font.pixelSize: 14; lineHeight: 1.05
                            }
                        }
                    }
                }
                StatCard {
                    Layout.preferredWidth: 470; Layout.fillHeight: true
                    title: root.t("SOFTWARE UPDATE (OTA)", "ATUALIZAÇÃO (OTA)")
                    readonly property string st: device.updateState
                    Column {
                        width: parent.width; spacing: 10
                        HubText {
                            width: parent.width; wrapMode: Text.Wrap; font.pixelSize: 20; color: ps.text
                            text: {
                                const st = device.updateState, v = device.updateVersion
                                if (st === "unconfigured") return root.t("No update source configured", "Nenhuma fonte de atualização configurada")
                                if (st === "checking") return root.t("Checking for updates…", "Procurando atualizações…")
                                if (st === "upToDate") return root.t("Up to date", "Sistema atualizado") + "  ·  " + (device.info.appVersion || "")
                                if (st === "available") return root.t("Version ", "Versão ") + v + root.t(" available", " disponível")
                                if (st === "downloading") return root.t("Downloading ", "Baixando ") + v + "  ·  " + Math.round(device.updateProgress * 100) + "%"
                                if (st === "ready") return root.t("Version ", "Versão ") + v + root.t(" ready to install", " pronta para instalar")
                                if (st === "installing") return root.t("Installing… the app will restart", "Instalando… o app vai reiniciar")
                                if (st === "error") return root.t("Update failed: ", "Falha na atualização: ") + device.updateError
                                return root.t("Version ", "Versão ") + (device.info.appVersion || "")
                            }
                        }
                        Rectangle {
                            visible: device.updateState === "downloading"
                            width: parent.width; height: 4; radius: 2; color: ps.line
                            Rectangle { width: parent.width * device.updateProgress; height: 4; radius: 2; color: ps.accent }
                        }
                        HubText {
                            width: parent.width; wrapMode: Text.Wrap; maximumLineCount: 3; elide: Text.ElideRight
                            visible: text !== ""
                            text: device.updateState === "unconfigured"
                                  ? root.t("Set the manifest address on the PC setup page, or send a package from there.", "Configure o endereço do manifesto pela página do PC, ou envie um pacote por lá.")
                                  : device.updateNotes
                            color: ps.muted; font.pixelSize: 14
                        }
                        HubText {
                            visible: device.lastCheck !== ""
                            text: root.t("Last check ", "Última verificação ") + device.lastCheck + (device.info.updateSource ? "  ·  " + device.info.updateSource : "")
                            color: ps.muted; font.pixelSize: 13
                        }
                        Row {
                            spacing: 8
                            HubButton {
                                implicitHeight: 44
                                visible: device.updateState !== "unconfigured"
                                enabled: ["idle", "upToDate", "error"].includes(device.updateState)
                                text: root.t("Check now", "Verificar agora"); onClicked: device.checkForUpdates()
                            }
                            HubButton {
                                implicitHeight: 44; selected: true
                                visible: device.updateState === "available" || device.updateState === "ready"
                                text: device.updateState === "ready" ? root.t("Install and restart", "Instalar e reiniciar") : root.t("Download", "Baixar")
                                onClicked: device.updateState === "ready" ? device.installUpdate() : device.downloadUpdate()
                            }
                        }
                    }
                }
                StatCard {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    title: root.t("APPEARANCE", "APARÊNCIA")
                    Column {
                        spacing: 10
                        Row {
                            spacing: 8
                            Repeater {
                                model: [["black", "#000000", "Black", "Preto"], ["blue", "#003791", "Blue", "Azul"], ["white", "#dfe5ee", "White", "Branco"]]
                                Rectangle {
                                    id: swatch
                                    required property var modelData
                                    width: 104; height: 48; radius: 24
                                    color: root.theme === modelData[0] ? ps.pressed : "transparent"
                                    border.color: root.theme === modelData[0] ? ps.focus : ps.line; border.width: root.theme === modelData[0] ? 2 : 1
                                    Row {
                                        anchors.centerIn: parent; spacing: 8
                                        Rectangle { width: 18; height: 18; radius: 9; color: swatch.modelData[1]; border.color: ps.muted; anchors.verticalCenter: parent.verticalCenter }
                                        HubText { text: root.t(swatch.modelData[2], swatch.modelData[3]); color: ps.text; font.pixelSize: 15; anchors.verticalCenter: parent.verticalCenter }
                                    }
                                    TapHandler { onTapped: root.theme = swatch.modelData[0] }
                                }
                            }
                        }
                        Row {
                            spacing: 8
                            HubButton { implicitHeight: 44; implicitWidth: 160; text: "Português (BR)"; selected: root.lang === "pt"; onClicked: root.lang = "pt" }
                            HubButton { implicitHeight: 44; implicitWidth: 120; text: "English"; selected: root.lang === "en"; onClicked: root.lang = "en" }
                        }
                        HubText { text: root.t("SET UP FROM A PC OR PHONE", "CONFIGURAR PELO PC OU CELULAR"); color: ps.muted; font.pixelSize: 13; font.letterSpacing: 1.1 }
                        HubText {
                            width: 380; elide: Text.ElideRight
                            text: setup.running ? (setup.addresses[0] || root.t("No network", "Sem rede")) : root.t("Setup page off", "Página de configuração desligada")
                            color: ps.glow; font.pixelSize: 17
                        }
                        Row {
                            spacing: 12; visible: setup.running
                            HubText { text: root.t("Code ", "Código ") + setup.code; color: ps.text; font.pixelSize: 22; font.letterSpacing: 2; anchors.verticalCenter: parent.verticalCenter }
                            HubButton { implicitHeight: 36; implicitWidth: 120; text: root.t("New code", "Novo código"); onClicked: setup.newCode() }
                        }
                    }
                }
                StatCard {
                    Layout.preferredWidth: 270; Layout.fillHeight: true
                    id: accountCard
                    title: root.t("ACCOUNT", "CONTA")
                    Column {
                        spacing: 2
                        HubButton { implicitHeight: 44; text: dashboard.busy ? root.t("Connecting…", "Conectando…") : root.t("Connect PSN", "Conectar PSN"); selected: true; enabled: dashboard.native && !dashboard.busy; onClicked: loginDialog.open() }
                        HubButton { implicitHeight: 44; text: root.t("Disconnect PSN", "Desconectar PSN"); enabled: dashboard.live || dashboard.busy; onClicked: dashboard.disconnectPsn() }
                        HubButton { implicitHeight: 44; text: root.t("Forget saved login", "Esquecer login salvo"); enabled: dashboard.native; onClicked: dashboard.forgetLogin() }
                        HubButton { implicitHeight: 44; text: root.t("Preview platinum", "Testar platina"); onClicked: root.celebration = true }
                    }
                }
            }
            // Spotify: now playing, controls, devices and playlists (Spotify Web API, live).
            Item {
                HubText {
                    anchors.centerIn: parent; width: 1300; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap
                    visible: !spotify.connected
                    text: (spotify.configured ? root.t("Connect your Spotify account from the setup page on a PC or phone: ", "Conecte sua conta do Spotify pela página de configuração no PC ou celular: ")
                                              : root.t("Set up Spotify from the setup page on a PC or phone (Client ID + sign-in): ", "Configure o Spotify pela página de configuração no PC ou celular (Client ID + login): "))
                          + (setup.addresses[0] || "") + root.t("  ·  code ", "  ·  código ") + setup.code
                    color: ps.subtext; font.pixelSize: 24
                }
                RowLayout {
                    anchors.fill: parent; spacing: 16; visible: spotify.connected
                    readonly property var p: spotify.player
                    StatCard {
                        id: nowCard
                        Layout.preferredWidth: 980; Layout.fillHeight: true
                        title: (spotify.player.playing ? root.t("NOW PLAYING", "TOCANDO AGORA") : root.t("PAUSED", "PAUSADO"))
                               + (spotify.player.device ? "  ·  " + spotify.player.device : "")
                        readonly property double position: Math.min(spotify.player.durationMs || 0,
                            (spotify.player.progressMs || 0) + (spotify.player.playing ? Math.max(0, root.nowMs - (spotify.player.at || root.nowMs)) : 0))
                        HubText {
                            visible: !!spotify.player.idle || !spotify.player.track
                            text: spotify.error === "premium" ? root.t("Spotify Premium is required to control playback.", "É preciso Spotify Premium para controlar a reprodução.")
                                  : root.t("Nothing playing. Pick a playlist or a device.", "Nada tocando. Escolha uma playlist ou um aparelho.")
                            color: ps.subtext; font.pixelSize: 20
                        }
                        Row {
                            visible: !spotify.player.idle && !!spotify.player.track
                            spacing: 24
                            Rectangle {
                                width: 196; height: 196; radius: 12; color: ps.deep; clip: true
                                Image { anchors.fill: parent; source: spotify.player.image || ""; asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 392 }
                            }
                            Column {
                                width: 680; spacing: 6
                                HubText { width: parent.width; elide: Text.ElideRight; text: spotify.player.track || ""; color: ps.text; font.pixelSize: 30; font.weight: Font.Normal }
                                HubText { width: parent.width; elide: Text.ElideRight; text: spotify.player.artist || ""; color: ps.subtext; font.pixelSize: 19 }
                                HubText { width: parent.width; elide: Text.ElideRight; text: spotify.player.album || ""; color: ps.muted; font.pixelSize: 15 }
                                Item { width: 1; height: 8 }
                                Item {
                                    width: parent.width; height: 22
                                    Rectangle {
                                        y: 8; width: parent.width; height: 6; radius: 3; color: ps.line
                                        Rectangle { width: parent.width * (spotify.player.durationMs ? nowCard.position / spotify.player.durationMs : 0); height: 6; radius: 3; color: "#1ed760" }
                                    }
                                    TapHandler { onTapped: point => spotify.seek(Math.round(point.position.x / parent.width * (spotify.player.durationMs || 0))) }
                                }
                                Row {
                                    width: parent.width
                                    HubText { width: parent.width / 2; text: root.mmss(nowCard.position); color: ps.muted; font.pixelSize: 13 }
                                    HubText { width: parent.width / 2; horizontalAlignment: Text.AlignRight; text: root.mmss(spotify.player.durationMs || 0); color: ps.muted; font.pixelSize: 13 }
                                }
                                Row {
                                    spacing: 14
                                    Repeater {
                                        model: [
                                            ["shuffle", () => spotify.toggleShuffle(), !!spotify.player.shuffle],
                                            ["prev", () => spotify.previous(), false],
                                            [spotify.player.playing ? "pause" : "play", () => spotify.togglePlay(), true],
                                            ["next", () => spotify.next(), false],
                                            [spotify.player.repeat === "track" ? "repeat1" : "repeat", () => spotify.cycleRepeat(), spotify.player.repeat !== "off"]
                                        ]
                                        Rectangle {
                                            required property var modelData
                                            required property int index
                                            readonly property bool main: index === 2
                                            width: main ? 60 : 48; height: width; radius: width / 2
                                            anchors.verticalCenter: parent.verticalCenter
                                            color: main ? ps.focus : ctrlTap.pressed ? ps.pressed : "transparent"
                                            MediaIcon {
                                                anchors.centerIn: parent; width: main ? 30 : 26; height: width; kind: modelData[0]
                                                tint: main ? ps.onFocus : modelData[2] ? "#1ed760" : ps.subtext
                                            }
                                            TapHandler { id: ctrlTap; onTapped: modelData[1]() }
                                        }
                                    }
                                    Item { width: 20; height: 1 }
                                    HubText { anchors.verticalCenter: parent.verticalCenter; text: root.t("Volume", "Volume"); color: ps.muted; font.pixelSize: 14; visible: spotify.player.volume >= 0 }
                                    Slider {
                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: spotify.player.volume >= 0
                                        width: 200; from: 0; to: 100; stepSize: 1
                                        value: spotify.player.volume || 0
                                        onMoved: volumeDelay.restart()
                                        Timer { id: volumeDelay; interval: 250; onTriggered: spotify.setVolume(parent.value) }
                                    }
                                }
                            }
                        }
                    }
                    StatCard {
                        Layout.fillWidth: true; Layout.fillHeight: true
                        title: root.t("YOUR PLAYLISTS", "SUAS PLAYLISTS") + "  ·  " + spotify.playlists.length
                               + (spotify.error ? "  ·  " + (spotify.error === "noDevice" ? root.t("open Spotify on a device first", "abra o Spotify em algum aparelho primeiro")
                                                          : spotify.error === "premium" ? root.t("Premium required", "precisa de Premium")
                                                          : root.t("Spotify said: ", "Spotify recusou: ") + spotify.error) : "")
                        // Songs of the opened playlist (tap a song to play it inside the playlist).
                        Item {
                            id: trackPanel
                            visible: !!spotify.openList.uri
                            width: parent.width; height: parent.height - 46
                            Row {
                                id: trackHeader
                                spacing: 10; height: 34
                                HubButton { implicitHeight: 32; implicitWidth: 120; text: root.t("‹ Playlists", "‹ Playlists"); onClicked: spotify.closePlaylist() }
                                HubButton { implicitHeight: 32; implicitWidth: 130; selected: true; text: root.t("Play all", "Tocar tudo"); onClicked: spotify.playContext(spotify.openList.uri) }
                                HubText {
                                    anchors.verticalCenter: parent.verticalCenter; width: trackPanel.width - 280; elide: Text.ElideRight
                                    text: (spotify.openList.name || "") + "  ·  " + (spotify.openList.tracks || []).length + root.t(" songs", " músicas") + (spotify.openList.loading ? "…" : "")
                                    color: ps.subtext; font.pixelSize: 15
                                }
                            }
                            HubText {
                                y: 60; visible: !spotify.openList.loading && (spotify.openList.tracks || []).length === 0
                                text: spotify.openList.error === "restricted"
                                      ? root.t("Spotify does not let apps read this playlist (Spotify-made lists). Use Play all.", "O Spotify não deixa apps lerem esta playlist (listas feitas pelo Spotify). Use Tocar tudo.")
                                      : root.t("No songs loaded.", "Nenhuma música carregada.")
                                color: ps.muted; font.pixelSize: 15
                            }
                            ListView {
                                id: trackList
                                y: 42; width: parent.width; height: parent.height - 42
                                clip: true; spacing: 2
                                model: spotify.openList.tracks || []
                                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                                delegate: Rectangle {
                                    required property var modelData
                                    required property int index
                                    readonly property bool current: spotify.player.track === modelData.name && spotify.player.context === spotify.openList.uri
                                    width: trackList.width - 14; height: 38; radius: 8
                                    color: trackTap.pressed ? ps.pressed : current ? ps.hover : "transparent"
                                    HubText { x: 8; width: 30; anchors.verticalCenter: parent.verticalCenter; text: index + 1; color: ps.muted; font.pixelSize: 13 }
                                    HubText {
                                        x: 42; width: parent.width - 120; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideRight
                                        text: modelData.name + (modelData.artist ? "  ·  " + modelData.artist : "")
                                        color: current ? "#1ed760" : ps.text; font.pixelSize: 15
                                    }
                                    HubText { anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; text: root.mmss(modelData.durationMs); color: ps.muted; font.pixelSize: 13 }
                                    TapHandler { id: trackTap; onTapped: spotify.playTrack(spotify.openList.uri, modelData.uri) }
                                }
                            }
                        }
                        ListView {
                            id: playlistList
                            visible: !spotify.openList.uri
                            width: parent.width; height: parent.height - 46
                            orientation: ListView.Horizontal; spacing: 14; clip: true
                            model: spotify.playlists
                            ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }
                            delegate: Item {
                                required property var modelData
                                width: 150; height: playlistList.height
                                readonly property bool current: spotify.player.context === modelData.uri
                                Rectangle {
                                    width: 150; height: 150; radius: 10; color: ps.deep; clip: true
                                    border.color: parent.current ? "#1ed760" : "transparent"; border.width: 3
                                    Image { anchors.fill: parent; anchors.margins: parent.border.width; source: modelData.image || ""; asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 300 }
                                }
                                HubText { y: 156; width: 150; elide: Text.ElideRight; text: modelData.name; color: parent.current ? "#1ed760" : ps.text; font.pixelSize: 15 }
                                HubText { y: 176; width: 150; elide: Text.ElideRight; visible: modelData.tracks > 0; text: modelData.tracks + root.t(" songs", " músicas"); color: ps.muted; font.pixelSize: 12 }
                                TapHandler { onTapped: spotify.openPlaylist(modelData.uri, modelData.name) }
                            }
                        }
                        Row {
                            y: parent.height - 38; spacing: 8
                            HubText { text: root.t("Play on:", "Tocar em:"); color: ps.muted; font.pixelSize: 13; anchors.verticalCenter: parent.verticalCenter }
                            Repeater {
                                model: spotify.devices
                                Rectangle {
                                    required property var modelData
                                    height: 30; width: devLabel.implicitWidth + 22; radius: 15
                                    color: modelData.active ? "#1ed760" : "transparent"; border.color: modelData.active ? "#1ed760" : ps.line
                                    HubText { id: devLabel; anchors.centerIn: parent; text: modelData.name; color: modelData.active ? "#000" : ps.subtext; font.pixelSize: 13 }
                                    TapHandler { onTapped: spotify.transfer(modelData.id) }
                                }
                            }
                        }
                    }
                }
            }
        }
        RowLayout {
            x: 48; y: 432; width: 1824; height: 24
            HubText { text: "PSNHUB"; color: ps.muted; font.pixelSize: 16; font.letterSpacing: 1.2 }
            HubText { text: root.t("   /   Your personal trophy companion", "   /   Seu companheiro de troféus"); color: ps.muted; font.pixelSize: 16 }
            Item { Layout.fillWidth: true }
            HubText { text: dashboard.status; color: ps.subtext; font.pixelSize: 16; font.letterSpacing: 0.4; Layout.maximumWidth: 1000; elide: Text.ElideRight }
        }
        Rectangle {
            x: 520; y: root.toastVisible ? 90 : 50
            width: 880; height: 130; radius: 16
            color: ps.dialog; border.color: ps.line
            opacity: root.toastVisible ? 1 : 0
            visible: opacity > 0
            Behavior on y { NumberAnimation { duration: 350; easing.type: Easing.OutCubic } }
            Behavior on opacity { NumberAnimation { duration: 250 } }
            Row {
                anchors.centerIn: parent; spacing: 24
                Item {
                    width: 80; height: 80
                    Image {
                        id: trophyArtwork
                        anchors.fill: parent
                        source: !root.celebration && root.toastVisible ? root.notice.iconUrl || "" : ""
                        asynchronous: true; smooth: true; fillMode: Image.PreserveAspectFit
                    }
                    Trophy { anchors.centerIn: parent; visible: trophyArtwork.status !== Image.Ready; tint: root.celebration ? ps.platinum : root.trophyColor; width: 62; height: 62 }
                }
                Column {
                    spacing: 8
                    HubText { width: 720; elide: Text.ElideRight; text: root.celebration ? root.t("Platinum unlocked · DEMO", "Platina desbloqueada · DEMO") : root.notice.name || root.t("Trophy unlocked", "Troféu desbloqueado"); color: ps.text; font.pixelSize: 25 }
                    HubText { width: 720; elide: Text.ElideRight; text: root.celebration ? root.t("A moment worth celebrating. · DEMO", "Um momento para comemorar. · DEMO") : [root.notice.game, root.notice.platform, root.notice.earnedTime].filter(Boolean).join("  ·  "); color: ps.subtext; font.pixelSize: 18 }
                }
            }
            TapHandler { onTapped: root.celebration = false }
        }
        Timer { interval: 4500; running: root.celebration; onTriggered: root.celebration = false }
    }

    Rectangle {
        id: guideReader
        anchors.fill: parent
        visible: !!device.guide.url
        color: ps.dialog
        MouseArea { anchors.fill: parent; onWheel: wheel => wheel.accepted = true }
        Item {
            width: 1920; height: 480
            scale: Math.min(root.width / width, root.height / height)
            anchors.centerIn: parent
            RowLayout {
                x: 48; y: 18; width: 1824; height: 50; spacing: 16
                HubText {
                    Layout.fillWidth: true; elide: Text.ElideRight
                    text: device.guide.title || root.t("Trophy guide", "Guia de troféus")
                    color: ps.text; font.pixelSize: 26; font.weight: Font.Normal
                }
                HubText { text: root.t("Source: PowerPyx", "Fonte: PowerPyx"); color: ps.muted; font.pixelSize: 14 }
                HubButton { implicitHeight: 46; selected: true; text: root.t("Close", "Fechar"); onClicked: device.closeGuide() }
            }
            HubText {
                anchors.centerIn: parent
                visible: !!device.guide.loading || !!device.guide.error
                text: device.guide.loading ? root.t("Loading guide…", "Carregando guia…")
                      : root.t("Could not load the guide. Check the internet connection.", "Não deu para carregar o guia. Verifique a internet.")
                color: ps.subtext; font.pixelSize: 22
            }
            ListView {
                id: guideList
                x: 48; y: 80; width: 1824; height: 380
                clip: true; spacing: 6
                model: device.guide.blocks || []
                onModelChanged: positionViewAtBeginning()
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AlwaysOn; width: 14 }
                delegate: Row {
                    required property var modelData
                    width: guideList.width - 30
                    spacing: 10
                    leftPadding: modelData.kind === "li" ? 26 : 0
                    topPadding: modelData.kind === "h" ? 14 : 0
                    Trophy { visible: !!modelData.trophy; width: 26; height: 26; tint: root.tierColor(modelData.trophy || "") }
                    HubText {
                        width: parent.width - parent.leftPadding - (modelData.trophy ? 36 : 0)
                        wrapMode: Text.Wrap
                        text: (modelData.kind === "li" ? "•  " : "") + modelData.text
                        color: modelData.kind === "h" ? ps.glow : ps.text
                        font.pixelSize: modelData.kind === "h" ? 24 : 19
                        font.weight: modelData.kind === "h" ? Font.Normal : Font.Light
                    }
                }
            }
        }
    }

    Dialog {
        id: loginDialog
        anchors.centerIn: parent
        width: Math.min(root.width - 32, 620)
        title: root.t("Connect your PlayStation account", "Conecte sua conta PlayStation")
        modal: true
        background: Rectangle { radius: 18; color: ps.dialog; border.color: ps.line }
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: { dashboard.connectPsn(tokenField.text, rememberBox.checked); tokenField.clear() }
        onRejected: tokenField.clear()
        onClosed: tokenField.clear()
        ColumnLayout {
            width: parent.width
            spacing: 14
            Label {
                text: root.t("Sign in to PlayStation in your browser. Open the Sony page and paste only the 64-character npsso value below.", "Entre na PlayStation pelo navegador. Abra a página da Sony e cole abaixo apenas o valor npsso de 64 caracteres.")
                Layout.fillWidth: true; wrapMode: Text.Wrap
            }
            Button { text: root.t("Open Sony NPSSO page", "Abrir página NPSSO da Sony"); onClicked: dashboard.openLoginHelp() }
            TextField {
                id: tokenField
                Layout.fillWidth: true
                placeholderText: root.t("NPSSO — paste locally, never in chat", "NPSSO — cole só aqui, nunca em chats")
                echoMode: TextInput.Password
                maximumLength: 256
                selectByMouse: true
            }
            CheckBox {
                id: rememberBox
                checked: true
                text: root.t("Remember on this device (connects automatically; stored in the system credential vault)", "Lembrar neste aparelho (conecta sozinho; guardado no cofre de senhas do sistema)")
            }
            Label {
                text: root.t("Tracks PS3, PS4 and PS5 every 60 seconds after indexing history. The session stays in memory; with Remember on, the login is saved in the system vault.", "Acompanha PS3, PS4 e PS5 a cada 60 segundos depois de indexar o histórico. Com Lembrar ligado, o login fica no cofre do sistema.")
                Layout.fillWidth: true; wrapMode: Text.Wrap
            }
        }
    }
}
