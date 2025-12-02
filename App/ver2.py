import sys
import serial
import serial.tools.list_ports

from PyQt5 import uic
from PyQt5.QtWidgets import QApplication, QMainWindow, QVBoxLayout, QSlider
from PyQt5.QtCore import QTimer

import pyqtgraph as pg


class PSWKitWindow(QMainWindow):
    def __init__(self):
        super().__init__()

        # Load giao diện từ file .ui
        uic.loadUi("dashboard.ui", self)

        # ===== Biến trạng thái =====
        self.ser = None
        self.led_on = False          # LED on-board (SPARE2)
        self.relay_state = {1: False, 2: False, 3: False, 4: False}

        # ===== Gắn signal cho các nút chính =====
        self.btnRefresh.clicked.connect(self.refresh_ports)
        self.btnConnect.clicked.connect(self.toggle_connect)

        self.btnR1.clicked.connect(lambda: self.toggle_relay(1, self.btnR1))
        self.btnR2.clicked.connect(lambda: self.toggle_relay(2, self.btnR2))
        self.btnR3.clicked.connect(lambda: self.toggle_relay(3, self.btnR3))
        self.btnR4.clicked.connect(lambda: self.toggle_relay(4, self.btnR4))

        self.btnBuz.clicked.connect(lambda: self.send_cmd("BUZ"))
        self.btnLed.clicked.connect(self.toggle_led)
        self.btnRead.clicked.connect(lambda: self.send_cmd("READ"))

        self.btnClean.clicked.connect(lambda: self.logg.clear())

        # Auto READ
        self.checkAutoRead.stateChanged.connect(self.on_auto_read_changed)

        # ===== Điều khiển OLED (2 dòng) =====
        # editOled1, editOled2, btnOled1, btnOled2 phải tồn tại trong .ui
        self.btnOled1.clicked.connect(self.send_oled1)
        self.btnOled2.clicked.connect(self.send_oled2)

        # ===== Timer đọc Serial =====
        self.timer = QTimer()
        self.timer.setInterval(100)                # 100 ms
        self.timer.timeout.connect(self.read_serial)

        # ===== Timer Auto READ (gửi READ định kỳ) =====
        self.auto_timer = QTimer()
        self.auto_timer.setInterval(500)           # 500 ms
        self.auto_timer.timeout.connect(self.auto_read_tick)

        # ===== Slider RGB cho WS2812 =====
        # Tìm đúng QSlider theo objectName trong .ui
        self.sliderR = self.findChild(QSlider, "sliderR")
        self.sliderG = self.findChild(QSlider, "sliderG")
        self.sliderB = self.findChild(QSlider, "sliderB")

        for s in (self.sliderR, self.sliderG, self.sliderB):
            if isinstance(s, QSlider):
                s.setMinimum(0)
                s.setMaximum(255)
            else:
                # nếu .ui đang sai, log để biết tên nào lỗi
                if s is not None:
                    self.log(f"WARNING: {s.objectName()} khong phai QSlider (type={type(s)})")
                else:
                    self.log("WARNING: Khong tim thay sliderR / sliderG / sliderB trong .ui")

        # thay đổi giá trị -> update labels + preview
        if isinstance(self.sliderR, QSlider):
            self.sliderR.valueChanged.connect(self.update_rgb_labels)
            self.sliderR.sliderReleased.connect(self.send_rgb_from_sliders)
        if isinstance(self.sliderG, QSlider):
            self.sliderG.valueChanged.connect(self.update_rgb_labels)
            self.sliderG.sliderReleased.connect(self.send_rgb_from_sliders)
        if isinstance(self.sliderB, QSlider):
            self.sliderB.valueChanged.connect(self.update_rgb_labels)
            self.sliderB.sliderReleased.connect(self.send_rgb_from_sliders)

        # ===== Khởi tạo ban đầu =====
        self.refresh_ports()
        self.reset_status_labels()
        self.update_rgb_labels()        # cập nhật số + ô preview màu
        self.update_conn_label(False)   # label CONNECTED/DISCONNECTED
        self.update_all_relay_labels()  # tất cả relay OFF lúc start

        # ===== Khởi tạo đồ thị ADC1 =====
        self.adc_history = []
        self.history_len = 200          # số điểm tối đa trên đồ thị
        self.init_plot()

    # ------------------------------------------------------------------
    # Khởi tạo pyqtgraph vào plotWidget
    # ------------------------------------------------------------------
    def init_plot(self):
        layout = QVBoxLayout(self.plotWidget)
        layout.setContentsMargins(0, 0, 0, 0)

        self.plot = pg.PlotWidget()
        layout.addWidget(self.plot)

        self.plot.setTitle("ADC1 realtime")
        self.plot.setLabel("left", "Value")
        self.plot.setLabel("bottom", "Time")
        self.plot.showGrid(x=True, y=True)

        # đường plot chính
        self.plot_curve = self.plot.plot([], [], pen='y')

    # ------------------------------------------------------------------
    # Serial: quét cổng
    # ------------------------------------------------------------------
    def refresh_ports(self):
        self.comboPort.clear()
        ports = serial.tools.list_ports.comports()
        for p in ports:
            self.comboPort.addItem(p.device)
        self.log("Ports refreshed.")

    # ------------------------------------------------------------------
    # Cập nhật label trạng thái kết nối
    # ------------------------------------------------------------------
    def update_conn_label(self, connected: bool):
        """Cập nhật màu + text của labelStatus khi connect/disconnect."""
        if connected:
            text = "CONNECTED"
            style = (
                "background-color: rgb(0, 200, 0);"
                "color: white;"
                "border: 1px solid black;"
                "padding: 2px;"
            )
        else:
            text = "DISCONNECTED"
            style = (
                "background-color: rgb(150, 75, 0);"
                "color: white;"
                "border: 1px solid black;"
                "padding: 2px;"
            )

        self.labelStatus.setText(text)
        self.labelStatus.setStyleSheet(style)

    # ------------------------------------------------------------------
    # Cập nhật label trạng thái relay
    # ------------------------------------------------------------------
    def update_relay_label(self, idx: int, state: bool):
        """
        state = True  -> ON (xanh)
        state = False -> OFF (nâu)
        """
        label_map = {
            1: self.labelR1State,
            2: self.labelR2State,
            3: self.labelR3State,
            4: self.labelR4State,
        }
        lbl = label_map.get(idx)
        if lbl is None:
            return

        if state:
            text = "ON"
            style = (
                "background-color: rgb(0, 200, 0);"
                "color: white;"
                "border: 1px solid black;"
                "padding: 2px;"
            )
        else:
            text = "OFF"
            style = (
                "background-color: rgb(150, 75, 0);"
                "color: white;"
                "border: 1px solid black;"
                "padding: 2px;"
            )
        lbl.setText(text)
        lbl.setStyleSheet(style)

    def update_all_relay_labels(self):
        for i in range(1, 5):
            state = self.relay_state.get(i, False)
            self.update_relay_label(i, state)

    # ------------------------------------------------------------------
    # Connect / Disconnect
    # ------------------------------------------------------------------
    def toggle_connect(self, checked):
        if checked:
            # Connect
            port = self.comboPort.currentText()
            if not port:
                self.log("No COM port selected.")
                self.btnConnect.setChecked(False)
                self.update_conn_label(False)
                return

            try:
                self.ser = serial.Serial(port, 115200, timeout=0.1)
                self.log(f"Connected to {port}")
                self.btnConnect.setText("Disconnect")
                self.timer.start()
                self.update_conn_label(True)
                self.send_cmd("INFO")
            except Exception as e:
                self.log(f"Connect failed: {e}")
                self.ser = None
                self.btnConnect.setChecked(False)
                self.update_conn_label(False)
        else:
            # Disconnect
            self.timer.stop()
            self.auto_timer.stop()
            self.checkAutoRead.setChecked(False)
            if self.ser:
                self.ser.close()
                self.ser = None
            self.btnConnect.setText("Connect")
            self.log("Disconnected.")
            self.update_conn_label(False)

    # ------------------------------------------------------------------
    # Gửi lệnh xuống ESP32
    # ------------------------------------------------------------------
    def send_cmd(self, cmd: str):
        if not self.ser or not self.ser.is_open:
            self.log("Not connected.")
            return
        try:
            line = (cmd + "\n").encode("utf-8")
            self.ser.write(line)
            self.log(f">>> {cmd}")
        except Exception as e:
            self.log(f"Send error: {e}")

    # ------------------------------------------------------------------
    # Đọc dữ liệu từ Serial
    # ------------------------------------------------------------------
    def read_serial(self):
        if not self.ser or not self.ser.is_open:
            return
        try:
            while self.ser.in_waiting:
                line = self.ser.readline().decode("utf-8", errors="ignore").strip()
                if line:
                    self.log(f"<<< {line}")
                    self.parse_line(line)
        except Exception as e:
            self.log(f"Read error: {e}")

    # ------------------------------------------------------------------
    # Auto READ: checkbox & timer
    # ------------------------------------------------------------------
    def on_auto_read_changed(self, state):
        if state != 0:
            if self.ser and self.ser.is_open:
                self.auto_timer.start()
                self.log("Auto READ: ON")
            else:
                self.log("Cannot enable Auto READ: not connected.")
                self.checkAutoRead.setChecked(False)
        else:
            self.auto_timer.stop()
            self.log("Auto READ: OFF")

    def auto_read_tick(self):
        if self.ser and self.ser.is_open:
            self.send_cmd("READ")
        else:
            self.auto_timer.stop()
            self.checkAutoRead.setChecked(False)

    # ------------------------------------------------------------------
    # Phân tích dữ liệu từ ESP32
    # STATUS;ADC=123,456,789;S=1,0,1,0,1;
    # ------------------------------------------------------------------
    def parse_line(self, line: str):
        if line.startswith("STATUS;"):
            try:
                parts = line.split(";")
                adc_vals = None
                s_vals = None

                for p in parts:
                    if p.startswith("ADC="):
                        adc_str = p[4:]
                        adc_vals = [int(x) for x in adc_str.split(",") if x != ""]
                    elif p.startswith("S="):
                        s_str = p[2:]
                        s_vals = [int(x) for x in s_str.split(",") if x != ""]

                # Cập nhật ADC
                if adc_vals and len(adc_vals) >= 3:
                    self.labelADC1.setText(str(adc_vals[0]))
                    self.labelADC2.setText(str(adc_vals[1]))
                    self.labelADC3.setText(str(adc_vals[2]))
                    # update plot cho ADC1
                    self.update_adc_plot(adc_vals[0])

                # Cập nhật Sensor
                if s_vals and len(s_vals) >= 5:
                    self.labelS1.setText(str(s_vals[0]))
                    self.labelS2.setText(str(s_vals[1]))
                    self.labelS3.setText(str(s_vals[2]))
                    self.labelS4.setText(str(s_vals[3]))
                    self.labelS5.setText(str(s_vals[4]))
            except Exception as e:
                self.log(f"Parse STATUS error: {e}")

    # ------------------------------------------------------------------
    # Cập nhật đồ thị ADC1
    # ------------------------------------------------------------------
    def update_adc_plot(self, adc1_value: int):
        self.adc_history.append(adc1_value)
        if len(self.adc_history) > self.history_len:
            self.adc_history = self.adc_history[-self.history_len:]

        x = list(range(len(self.adc_history)))
        y = self.adc_history
        self.plot_curve.setData(x, y)

    # ------------------------------------------------------------------
    # Điều khiển Relay & LED on-board
    # ------------------------------------------------------------------
    def toggle_relay(self, idx: int, btn):
        self.relay_state[idx] = not self.relay_state[idx]
        state = "ON" if self.relay_state[idx] else "OFF"
        self.send_cmd(f"R{idx} {state}")
        btn.setText(f"R{idx} {state}")
        self.update_relay_label(idx, self.relay_state[idx])

    def toggle_led(self):
        self.led_on = not self.led_on
        if self.led_on:
            self.send_cmd("LED ON")
            self.btnLed.setText("LED OFF")
        else:
            self.send_cmd("LED OFF")
            self.btnLed.setText("LED ON")

    # ------------------------------------------------------------------
    # RGB Slider cho WS2812
    # ------------------------------------------------------------------
    def update_rgb_labels(self):
        # nếu slider chưa tìm được hoặc không phải QSlider -> coi như 0
        r = self.sliderR.value() if isinstance(self.sliderR, QSlider) else 0
        g = self.sliderG.value() if isinstance(self.sliderG, QSlider) else 0
        b = self.sliderB.value() if isinstance(self.sliderB, QSlider) else 0

        self.labelRVal.setText(str(r))
        self.labelGVal.setText(str(g))
        self.labelBVal.setText(str(b))

        self.update_color_preview(r, g, b)

    def update_color_preview(self, r, g, b):
        # Chọn màu chữ trắng/đen tùy độ sáng
        brightness = 0.299 * r + 0.587 * g + 0.114 * b
        text_color = "white" if brightness < 128 else "black"

        self.labelColorPreview.setText(f"{r},{g},{b}")
        self.labelColorPreview.setStyleSheet(
            f"background-color: rgb({r}, {g}, {b});"
            f"color: {text_color};"
            "border: 1px solid black;"
        )

    def send_rgb_from_sliders(self):
        if not (isinstance(self.sliderR, QSlider) and
                isinstance(self.sliderG, QSlider) and
                isinstance(self.sliderB, QSlider)):
            self.log("RGB sliders not ready (check .ui).")
            return

        r = self.sliderR.value()
        g = self.sliderG.value()
        b = self.sliderB.value()
        cmd = f"RGB {r},{g},{b}"
        self.send_cmd(cmd)

    # ------------------------------------------------------------------
    # Gửi dữ liệu OLED
    # ------------------------------------------------------------------
    def send_oled1(self):
        txt = self.editOled1.text()
        self.send_cmd(f"OL1 {txt}")

    def send_oled2(self):
        txt = self.editOled2.text()
        self.send_cmd(f"OL2 {txt}")

    # ------------------------------------------------------------------
    # Misc
    # ------------------------------------------------------------------
    def reset_status_labels(self):
        self.labelADC1.setText("-")
        self.labelADC2.setText("-")
        self.labelADC3.setText("-")
        self.labelS1.setText("-")
        self.labelS2.setText("-")
        self.labelS3.setText("-")
        self.labelS4.setText("-")
        self.labelS5.setText("-")

    def log(self, text: str):
        self.logg.append(text)


if __name__ == "__main__":
    app = QApplication(sys.argv)
    win = PSWKitWindow()
    win.setWindowTitle("ESP32 KIT Tester (Dashboard)")
    win.resize(1200, 870)
    win.show()
    sys.exit(app.exec_())
