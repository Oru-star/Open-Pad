/*
 * OpenPad main.cpp
 *
 * Single-file Linux hardware-control service for the OpenPad control board.
 * Target: Orange Pi Zero 3W running Linux.
 *
 * Build:
 *   g++ -std=c++17 -O2 -Wall -Wextra -pedantic main.cpp -o openpad
 *
 * Run:
 *   ./openpad --help
 *
 * Important:
 *   - This is Linux userspace control software, not a bare-metal MCU image.
 *   - GPIO offsets and device nodes are intentionally configurable. Do not
 *     assume a schematic GPIO pin number is the same as a Linux gpiochip offset.
 *   - The I2S audio devices and USB hub are managed by Linux kernel drivers/ALSA.
 *   - CC1101 register access is provided, but RF frequency/modulation/power
 *     settings are deliberately not guessed. Set them only after deciding the
 *     legal operating band and the antenna/matching design.
 *   - PN7160 VEN reset/IRQ handling is provided; full NCI tag discovery is not
 *     implemented in this initial single-file bring-up utility.
 *
 * Environment variables:
 *   OPENPAD_I2C_DEV=/dev/i2c-0
 *   OPENPAD_SPI_DEV=/dev/spidev3.0
 *   OPENPAD_GPIOCHIP=/dev/gpiochip0
 *   OPENPAD_UART7_DEV=/dev/ttyS7       (set to the actual enabled UART device)
 *   OPENPAD_UART0_DEV=/dev/ttyS0       (set to the actual enabled UART device)
 *   OPENPAD_PWM_IR=/sys/class/pwm/pwmchipX/pwmY
 *
 * GPIO line offsets (decimal, from gpioinfo; NOT physical header pin numbers):
 *   OPENPAD_GPIO_NFC_VEN
 *   OPENPAD_GPIO_NFC_IRQ
 *   OPENPAD_GPIO_MIC_USB_OE_N
 *   OPENPAD_GPIO_MIC_LED_CTRL
 *   OPENPAD_GPIO_AUDIO_AMP_EN
 *   OPENPAD_GPIO_CC1101_CS
 *   OPENPAD_GPIO_CC1101_GDO0
 *   OPENPAD_GPIO_CC1101_GDO2
 *   OPENPAD_GPIO_IR_RX_RAW
 *   OPENPAD_GPIO_GESTURE_INT
 *
 * Sensor protocols:
 *   SHT45: I2C 0x44, high-precision measurement command 0xFD.
 *   SGP41: I2C 0x59, raw measurement 0x2619, conditioning 0x2612.
 */

#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iomanip>
#include <iostream>
#include <linux/gpio.h>
#include <linux/i2c-dev.h>
#include <linux/spi/spidev.h>
#include <map>
#include <memory>
#include <poll.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/ioctl.h>
#include <termios.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace openpad {

using namespace std::chrono_literals;

static std::string envOr(const char* key, const std::string& fallback = {}) {
    const char* value = std::getenv(key);
    return value ? std::string(value) : fallback;
}

static std::string gpioEnvName(const std::string& signal) {
    std::string key = "OPENPAD_GPIO_" + signal;
    for (char& c : key) {
        if (c == '-') c = '_';
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return key;
}

static int parseInt(const std::string& value, const std::string& name) {
    try {
        std::size_t used = 0;
        int result = std::stoi(value, &used, 0);
        if (used != value.size()) throw std::invalid_argument("extra characters");
        return result;
    } catch (...) {
        throw std::runtime_error("Invalid integer for " + name + ": " + value);
    }
}

static void checkIoctl(int rc, const std::string& what) {
    if (rc < 0) {
        throw std::runtime_error(what + ": " + std::strerror(errno));
    }
}

class Fd {
public:
    Fd() = default;
    explicit Fd(int fd) : fd_(fd) {}
    ~Fd() { reset(); }
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    Fd(Fd&& other) noexcept : fd_(other.fd_) { other.fd_ = -1; }
    Fd& operator=(Fd&& other) noexcept {
        if (this != &other) {
            reset();
            fd_ = other.fd_;
            other.fd_ = -1;
        }
        return *this;
    }
    int get() const { return fd_; }
    explicit operator bool() const { return fd_ >= 0; }
    void reset(int fd = -1) {
        if (fd_ >= 0) ::close(fd_);
        fd_ = fd;
    }
private:
    int fd_ = -1;
};

class I2cDevice {
public:
    I2cDevice(const std::string& path, uint8_t address) : address_(address) {
        int fd = ::open(path.c_str(), O_RDWR | O_CLOEXEC);
        if (fd < 0) throw std::runtime_error("Cannot open " + path + ": " + std::strerror(errno));
        fd_.reset(fd);
        checkIoctl(::ioctl(fd_.get(), I2C_SLAVE, address_), "I2C_SLAVE address 0x" + hex(address_));
    }

    void writeBytes(const std::vector<uint8_t>& bytes) {
        ssize_t n = ::write(fd_.get(), bytes.data(), bytes.size());
        if (n != static_cast<ssize_t>(bytes.size())) {
            throw std::runtime_error("I2C write failed: " + std::string(std::strerror(errno)));
        }
    }

    std::vector<uint8_t> readBytes(std::size_t count) {
        std::vector<uint8_t> bytes(count);
        ssize_t n = ::read(fd_.get(), bytes.data(), count);
        if (n != static_cast<ssize_t>(count)) {
            throw std::runtime_error("I2C read failed: " + std::string(std::strerror(errno)));
        }
        return bytes;
    }

    static std::string hex(uint8_t value) {
        std::ostringstream out;
        out << std::hex << std::uppercase << static_cast<int>(value);
        return out.str();
    }

private:
    Fd fd_;
    uint8_t address_;
};

static uint8_t sensirionCrc(const uint8_t* data, std::size_t len) {
    uint8_t crc = 0xFF;
    for (std::size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x31)
                               : static_cast<uint8_t>(crc << 1);
        }
    }
    return crc;
}

static uint16_t be16(const std::vector<uint8_t>& b, std::size_t i) {
    return static_cast<uint16_t>((static_cast<uint16_t>(b.at(i)) << 8) | b.at(i + 1));
}

struct AirSample {
    double temperatureC = 0.0;
    double humidityPct = 0.0;
};

static AirSample readSht45(const std::string& bus) {
    I2cDevice sht(bus, 0x44);
    sht.writeBytes({0xFD});             // high precision, no clock stretching
    std::this_thread::sleep_for(10ms);
    auto b = sht.readBytes(6);

    if (sensirionCrc(&b[0], 2) != b[2] || sensirionCrc(&b[3], 2) != b[5]) {
        throw std::runtime_error("SHT45 CRC check failed");
    }

    const uint16_t rawT = be16(b, 0);
    const uint16_t rawRh = be16(b, 3);

    AirSample sample;
    sample.temperatureC = -45.0 + 175.0 * static_cast<double>(rawT) / 65535.0;
    sample.humidityPct = -6.0 + 125.0 * static_cast<double>(rawRh) / 65535.0;
    sample.humidityPct = std::clamp(sample.humidityPct, 0.0, 100.0);
    return sample;
}

static std::array<uint8_t, 3> makeSensirionWord(uint16_t word) {
    uint8_t hi = static_cast<uint8_t>(word >> 8);
    uint8_t lo = static_cast<uint8_t>(word & 0xFF);
    return {hi, lo, sensirionCrc(std::array<uint8_t, 2>{hi, lo}.data(), 2)};
}

static uint16_t humidityToTicks(double rh) {
    rh = std::clamp(rh, 0.0, 100.0);
    return static_cast<uint16_t>(std::lround(rh * 65535.0 / 100.0));
}

static uint16_t temperatureToTicks(double tC) {
    tC = std::clamp(tC, -45.0, 130.0);
    return static_cast<uint16_t>(std::lround((tC + 45.0) * 65535.0 / 175.0));
}

struct Sgp41Sample {
    uint16_t vocRaw = 0;
    uint16_t noxRaw = 0;
};

static std::vector<uint8_t> sgpCommand(uint16_t command, double rh, double tC) {
    std::vector<uint8_t> tx{
        static_cast<uint8_t>(command >> 8),
        static_cast<uint8_t>(command & 0xFF)
    };
    auto rhWord = makeSensirionWord(humidityToTicks(rh));
    auto tWord = makeSensirionWord(temperatureToTicks(tC));
    tx.insert(tx.end(), rhWord.begin(), rhWord.end());
    tx.insert(tx.end(), tWord.begin(), tWord.end());
    return tx;
}

static void conditionSgp41(const std::string& bus) {
    // Sensirion specifies a 10-second conditioning period after sensor power-up.
    // Do not run repeatedly or for longer than the specified period.
    std::cout << "SGP41 conditioning: 10 one-second cycles (run only after sensor power-up).\n";
    for (int i = 0; i < 10; ++i) {
        AirSample air{25.0, 50.0};
        try { air = readSht45(bus); } catch (...) {
            std::cerr << "SHT45 unavailable; using SGP41 default compensation (25 C, 50% RH).\n";
        }
        I2cDevice sgp(bus, 0x59);
        sgp.writeBytes(sgpCommand(0x2612, air.humidityPct, air.temperatureC));
        std::this_thread::sleep_for(50ms);
        auto response = sgp.readBytes(3);
        if (sensirionCrc(&response[0], 2) != response[2]) {
            throw std::runtime_error("SGP41 conditioning CRC check failed");
        }
        std::cout << "Conditioning " << (i + 1) << "/10, VOC raw="
                  << be16(response, 0) << '\n';
        if (i != 9) std::this_thread::sleep_for(950ms);
    }
}

static Sgp41Sample readSgp41(const std::string& bus, const AirSample& air) {
    I2cDevice sgp(bus, 0x59);
    sgp.writeBytes(sgpCommand(0x2619, air.humidityPct, air.temperatureC));
    std::this_thread::sleep_for(50ms);
    auto b = sgp.readBytes(6);
    if (sensirionCrc(&b[0], 2) != b[2] || sensirionCrc(&b[3], 2) != b[5]) {
        throw std::runtime_error("SGP41 CRC check failed");
    }
    return {be16(b, 0), be16(b, 3)};
}

class GpioLine {
public:
    GpioLine(const std::string& signal, bool output, int initialValue = 0, bool bothEdges = false) {
        const std::string envName = gpioEnvName(signal);
        std::string offsetText = envOr(envName.c_str());
        if (offsetText.empty()) {
            throw std::runtime_error("Set " + envName + " to the gpiochip line offset (decimal, from gpioinfo)");
        }
        int offset = parseInt(offsetText, envName);
        if (offset < 0) throw std::runtime_error(envName + " cannot be negative");

        const std::string chip = envOr("OPENPAD_GPIOCHIP", "/dev/gpiochip0");
        int chipFd = ::open(chip.c_str(), O_RDONLY | O_CLOEXEC);
        if (chipFd < 0) throw std::runtime_error("Cannot open " + chip + ": " + std::strerror(errno));
        Fd chipHandle(chipFd);

        gpio_v2_line_request req{};
        req.offsets[0] = static_cast<uint32_t>(offset);
        req.num_lines = 1;
        std::strncpy(req.consumer, "openpad-main", sizeof(req.consumer) - 1);

        if (output) {
            req.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
            req.config.num_attrs = 1;
            req.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
            req.config.attrs[0].attr.values = initialValue ? 1ULL : 0ULL;
            req.config.attrs[0].mask = 1ULL;
        } else {
            req.config.flags = GPIO_V2_LINE_FLAG_INPUT;
            if (bothEdges) {
                req.config.flags |= GPIO_V2_LINE_FLAG_EDGE_RISING | GPIO_V2_LINE_FLAG_EDGE_FALLING;
                req.event_buffer_size = 32;
            }
        }

        checkIoctl(::ioctl(chipHandle.get(), GPIO_V2_GET_LINE_IOCTL, &req),
                   "GPIO_V2_GET_LINE_IOCTL for " + signal);
        line_.reset(req.fd);
    }

    void set(int value) {
        gpio_v2_line_values values{};
        values.mask = 1ULL;
        values.bits = value ? 1ULL : 0ULL;
        checkIoctl(::ioctl(line_.get(), GPIO_V2_LINE_SET_VALUES_IOCTL, &values),
                   "GPIO set");
    }

    int get() const {
        gpio_v2_line_values values{};
        values.mask = 1ULL;
        checkIoctl(::ioctl(line_.get(), GPIO_V2_LINE_GET_VALUES_IOCTL, &values),
                   "GPIO get");
        return (values.bits & 1ULL) ? 1 : 0;
    }

    int fd() const { return line_.get(); }

private:
    Fd line_;
};

static void watchGpio(const std::string& signal, int seconds) {
    GpioLine line(signal, false, 0, true);
    std::cout << "Watching " << signal << " for " << seconds
              << " s (Ctrl+C to stop)...\n";
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (std::chrono::steady_clock::now() < deadline) {
        pollfd pfd{line.fd(), POLLIN, 0};
        int rc = ::poll(&pfd, 1, 500);
        if (rc < 0 && errno != EINTR) throw std::runtime_error("GPIO poll failed");
        if (rc > 0 && (pfd.revents & POLLIN)) {
            gpio_v2_line_event ev{};
            ssize_t n = ::read(line.fd(), &ev, sizeof(ev));
            if (n != sizeof(ev)) throw std::runtime_error("GPIO event read failed");
            const char* edge = ev.id == GPIO_V2_LINE_EVENT_RISING_EDGE ? "rising" : "falling";
            std::cout << signal << " " << edge << " edge at "
                      << (ev.timestamp_ns / 1000000ULL) << " ms\n";
        }
    }
}

class SpiDevice {
public:
    explicit SpiDevice(const std::string& path, const std::string& csSignal = "CC1101_CS") {
        const std::string speedText = envOr("OPENPAD_SPI_SPEED_HZ", "500000");
        speedHz_ = static_cast<uint32_t>(parseInt(speedText, "OPENPAD_SPI_SPEED_HZ"));

        std::string csEnv = envOr(gpioEnvName(csSignal).c_str());
        if (!csEnv.empty()) {
            manualCs_ = std::make_unique<GpioLine>(csSignal, true, 1);
        }

        int fd = ::open(path.c_str(), O_RDWR | O_CLOEXEC);
        if (fd < 0) throw std::runtime_error("Cannot open " + path + ": " + std::strerror(errno));
        fd_.reset(fd);

        uint8_t mode = SPI_MODE_0;
        if (manualCs_) mode |= SPI_NO_CS;
        uint8_t bits = 8;
        checkIoctl(::ioctl(fd_.get(), SPI_IOC_WR_MODE, &mode), "Set SPI mode");
        checkIoctl(::ioctl(fd_.get(), SPI_IOC_WR_BITS_PER_WORD, &bits), "Set SPI word size");
        checkIoctl(::ioctl(fd_.get(), SPI_IOC_WR_MAX_SPEED_HZ, &speedHz_), "Set SPI speed");
    }

    std::vector<uint8_t> transfer(const std::vector<uint8_t>& tx) {
        std::vector<uint8_t> rx(tx.size(), 0);
        spi_ioc_transfer tr{};
        tr.tx_buf = reinterpret_cast<uint64_t>(tx.data());
        tr.rx_buf = reinterpret_cast<uint64_t>(rx.data());
        tr.len = static_cast<uint32_t>(tx.size());
        tr.speed_hz = speedHz_;
        tr.bits_per_word = 8;

        if (manualCs_) manualCs_->set(0);
        std::this_thread::sleep_for(2us);
        int rc = ::ioctl(fd_.get(), SPI_IOC_MESSAGE(1), &tr);
        if (manualCs_) {
            std::this_thread::sleep_for(2us);
            manualCs_->set(1);
        }
        checkIoctl(rc, "SPI transfer");
        return rx;
    }

private:
    Fd fd_;
    std::unique_ptr<GpioLine> manualCs_;
    uint32_t speedHz_ = 500000;
};

static uint8_t cc1101ReadStatus(SpiDevice& spi, uint8_t address) {
    auto rx = spi.transfer({static_cast<uint8_t>(address | 0xC0), 0x00});
    return rx.at(1);
}

static void cc1101Info() {
    const std::string path = envOr("OPENPAD_SPI_DEV", "/dev/spidev3.0");
    SpiDevice spi(path);
    (void)spi.transfer({0x30}); // SRES reset strobe
    std::this_thread::sleep_for(1ms);
    const uint8_t part = cc1101ReadStatus(spi, 0x30);
    const uint8_t version = cc1101ReadStatus(spi, 0x31);
    std::cout << "CC1101 status registers\n"
              << "  PARTNUM : 0x" << std::hex << std::uppercase << static_cast<int>(part) << "\n"
              << "  VERSION : 0x" << std::hex << std::uppercase << static_cast<int>(version) << "\n";
    if (part == 0xFF || version == 0xFF) {
        std::cout << "  Warning: all-ones response; check SPI pinmux, CS polarity and wiring.\n";
    }
}

static speed_t baudConstant(int baud) {
    switch (baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
#ifdef B230400
        case 230400: return B230400;
#endif
        default: throw std::runtime_error("Unsupported baud rate in this build: " + std::to_string(baud));
    }
}

static void uartMonitor(const std::string& uartName, int baud) {
    const char* envKey = uartName == "UART7" ? "OPENPAD_UART7_DEV" : "OPENPAD_UART0_DEV";
    std::string path = envOr(envKey);
    if (path.empty()) throw std::runtime_error("Set " + std::string(envKey) + " to the enabled Linux serial device");
    int fd = ::open(path.c_str(), O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (fd < 0) throw std::runtime_error("Cannot open " + path + ": " + std::strerror(errno));
    Fd serial(fd);

    termios tio{};
    if (::tcgetattr(serial.get(), &tio) < 0) throw std::runtime_error("tcgetattr failed");
    ::cfmakeraw(&tio);
    speed_t speed = baudConstant(baud);
    ::cfsetispeed(&tio, speed);
    ::cfsetospeed(&tio, speed);
    tio.c_cflag |= (CLOCAL | CREAD);
    tio.c_cflag &= ~CSTOPB;
    tio.c_cflag &= ~PARENB;
    tio.c_cflag &= ~CSIZE;
    tio.c_cflag |= CS8;
    if (::tcsetattr(serial.get(), TCSANOW, &tio) < 0) throw std::runtime_error("tcsetattr failed");

    std::cout << "Listening on " << uartName << " at " << baud << " baud (" << path
              << "). Ctrl+C to stop.\n";
    std::array<uint8_t, 256> buffer{};
    while (true) {
        pollfd pfd{serial.get(), POLLIN, 0};
        int rc = ::poll(&pfd, 1, 1000);
        if (rc < 0 && errno != EINTR) throw std::runtime_error("UART poll failed");
        if (rc > 0 && (pfd.revents & POLLIN)) {
            ssize_t n = ::read(serial.get(), buffer.data(), buffer.size());
            if (n > 0) {
                std::cout << std::hex << std::setfill('0');
                for (ssize_t i = 0; i < n; ++i) {
                    std::cout << std::setw(2) << static_cast<int>(buffer[static_cast<std::size_t>(i)]) << ' ';
                }
                std::cout << std::dec << std::setfill(' ') << '\n';
            }
        }
    }
}

static void runSensors() {
    const std::string bus = envOr("OPENPAD_I2C_DEV", "/dev/i2c-0");
    AirSample air{};
    bool haveSht = false;

    try {
        air = readSht45(bus);
        haveSht = true;
        std::cout << std::fixed << std::setprecision(2)
                  << "SHT45  temperature: " << air.temperatureC << " C\n"
                  << "       humidity:    " << air.humidityPct << " %RH\n";
    } catch (const std::exception& e) {
        std::cerr << "SHT45: " << e.what() << '\n';
    }

    try {
        if (!haveSht) air = {25.0, 50.0}; // SGP41 default compensation values
        auto sgp = readSgp41(bus, air);
        std::cout << "SGP41  VOC raw:     " << sgp.vocRaw << '\n'
                  << "       NOx raw:     " << sgp.noxRaw << '\n'
                  << "       (raw ticks; apply Sensirion gas-index algorithm for IAQ indices)\n";
    } catch (const std::exception& e) {
        std::cerr << "SGP41: " << e.what() << '\n';
    }
}

static void setSignal(const std::string& signal, int value) {
    GpioLine line(signal, true, value);
    line.set(value);
    std::cout << signal << " set to " << value << '\n';
}

static void nfcReset() {
    GpioLine ven("NFC_VEN", true, 0);
    ven.set(0);
    std::this_thread::sleep_for(10ms);
    ven.set(1);
    std::cout << "PN7160 VEN toggled low then high. NCI initialization/tag reading is not part of this initial utility.\n";
}

static void micUsbEnable(bool enable) {
    // MIC_USB_OE_N is active-low: 0 enables the USB data switch.
    setSignal("MIC_USB_OE_N", enable ? 0 : 1);
}

static void micLed(bool enable) {
    setSignal("MIC_LED_CTRL", enable ? 1 : 0);
}

static void ampEnable(bool enable) {
    setSignal("AUDIO_AMP_EN", enable ? 1 : 0);
}

static void writeTextFile(const std::string& path, const std::string& value) {
    int fd = ::open(path.c_str(), O_WRONLY | O_CLOEXEC);
    if (fd < 0) throw std::runtime_error("Cannot open " + path + ": " + std::strerror(errno));
    Fd file(fd);
    if (::write(file.get(), value.data(), value.size()) != static_cast<ssize_t>(value.size())) {
        throw std::runtime_error("Write failed for " + path + ": " + std::strerror(errno));
    }
}

static void irCarrier(int durationMs) {
    const std::string pwm = envOr("OPENPAD_PWM_IR");
    if (pwm.empty()) throw std::runtime_error("Set OPENPAD_PWM_IR to the exported Linux PWM channel directory");
    if (durationMs <= 0 || durationMs > 10000) throw std::runtime_error("Duration must be 1..10000 ms");
    constexpr uint64_t frequencyHz = 38000;
    constexpr uint64_t periodNs = 1000000000ULL / frequencyHz;
    const std::string period = pwm + "/period";
    const std::string duty = pwm + "/duty_cycle";
    const std::string enable = pwm + "/enable";

    writeTextFile(enable, "0");
    writeTextFile(duty, "0");
    writeTextFile(period, std::to_string(periodNs));
    writeTextFile(duty, std::to_string(periodNs / 2));
    writeTextFile(enable, "1");
    std::this_thread::sleep_for(std::chrono::milliseconds(durationMs));
    writeTextFile(enable, "0");
    writeTextFile(duty, "0");
    std::cout << "IR carrier generated at 38 kHz for " << durationMs << " ms.\n";
}

static void printHelp() {
    std::cout <<
R"(OpenPad Linux hardware control
==============================

Build:
  g++ -std=c++17 -O2 -Wall -Wextra -pedantic main.cpp -o openpad

Commands:
  --help                       Show this help
  --sensors                    Read SHT45 and SGP41 raw values
  --sgp41-condition             Run the SGP41's 10-second power-up conditioning
  --cc1101-info                 Reset CC1101 and read PARTNUM/VERSION registers
  --nfc-reset                   Toggle PN7160 NFC_VEN
  --gpio-set SIGNAL 0|1         Set a configured GPIO signal
  --gpio-watch SIGNAL [secs]    Watch both edges on a configured GPIO signal
  --mic-usb on|off              Enable/disable microphone USB switch
  --mic-led on|off              Turn microphone indicator LED on/off
  --amp on|off                  Enable/disable audio amplifiers
  --ir-carrier [duration_ms]    Generate 38 kHz IR carrier using Linux PWM
  --uart7 [baud]                Dump bytes from UART7 (Zigbee module interface)
  --uart0 [baud]                Dump bytes from UART0
  --version                     Print version

Examples:
  OPENPAD_I2C_DEV=/dev/i2c-0 ./openpad --sensors
  OPENPAD_GPIOCHIP=/dev/gpiochip0 OPENPAD_GPIO_NFC_VEN=12 ./openpad --nfc-reset
  OPENPAD_GPIOCHIP=/dev/gpiochip0 OPENPAD_GPIO_MIC_USB_OE_N=7 ./openpad --mic-usb on
  OPENPAD_SPI_DEV=/dev/spidev3.0 ./openpad --cc1101-info
  OPENPAD_UART7_DEV=/dev/ttyS7 ./openpad --uart7 115200

GPIO values:
  The value for OPENPAD_GPIO_<SIGNAL> is a gpiochip line OFFSET reported by
  `gpioinfo`, not a 40-pin header number. Find the correct chip, offset and
  alternate-function pinmux from the Orange Pi pinout/device-tree configuration.

Hardware covered by this initial file:
  - SHT45 and SGP41 over I2C0
  - CC1101 low-level SPI identification over SPI3
  - PN7160 enable/reset GPIO
  - Mic USB switch, mic indicator and audio amplifier enable GPIOs
  - IR 38 kHz PWM carrier
  - UART7/UART0 byte monitoring

Handled by Linux drivers / application layers:
  - USB2517 USB hub and USB peripherals
  - MAX98357A I2S audio (use ALSA)
  - USB microphone array (USB audio stack)
  - Display and touch input
  - Zigbee serial protocol / CC2652P firmware
  - NFC NCI and tag discovery
  - CC1101 RF profile, packet protocol and regulatory configuration
  - WS2812 timing-sensitive LED output
)";
}

static void run(int argc, char** argv) {
    if (argc < 2 || std::string(argv[1]) == "--help") {
        printHelp();
        return;
    }
    const std::string command = argv[1];

    if (command == "--version") {
        std::cout << "OpenPad control utility 0.1.0\n";
    } else if (command == "--sensors") {
        runSensors();
    } else if (command == "--sgp41-condition") {
        conditionSgp41(envOr("OPENPAD_I2C_DEV", "/dev/i2c-0"));
    } else if (command == "--cc1101-info") {
        cc1101Info();
    } else if (command == "--nfc-reset") {
        nfcReset();
    } else if (command == "--gpio-set") {
        if (argc != 4) throw std::runtime_error("Usage: --gpio-set SIGNAL 0|1");
        const int value = parseInt(argv[3], "GPIO value");
        if (value != 0 && value != 1) throw std::runtime_error("GPIO value must be 0 or 1");
        setSignal(argv[2], value);
    } else if (command == "--gpio-watch") {
        if (argc < 3 || argc > 4) throw std::runtime_error("Usage: --gpio-watch SIGNAL [seconds]");
        const int seconds = argc == 4 ? parseInt(argv[3], "seconds") : 30;
        if (seconds <= 0 || seconds > 86400) throw std::runtime_error("Seconds must be 1..86400");
        watchGpio(argv[2], seconds);
    } else if (command == "--mic-usb") {
        if (argc != 3) throw std::runtime_error("Usage: --mic-usb on|off");
        const std::string v = argv[2];
        if (v != "on" && v != "off") throw std::runtime_error("Use on or off");
        micUsbEnable(v == "on");
    } else if (command == "--mic-led") {
        if (argc != 3) throw std::runtime_error("Usage: --mic-led on|off");
        const std::string v = argv[2];
        if (v != "on" && v != "off") throw std::runtime_error("Use on or off");
        micLed(v == "on");
    } else if (command == "--amp") {
        if (argc != 3) throw std::runtime_error("Usage: --amp on|off");
        const std::string v = argv[2];
        if (v != "on" && v != "off") throw std::runtime_error("Use on or off");
        ampEnable(v == "on");
    } else if (command == "--ir-carrier") {
        const int duration = argc >= 3 ? parseInt(argv[2], "duration_ms") : 1000;
        irCarrier(duration);
    } else if (command == "--uart7" || command == "--uart0") {
        const int baud = argc >= 3 ? parseInt(argv[2], "baud") : 115200;
        uartMonitor(command == "--uart7" ? "UART7" : "UART0", baud);
    } else {
        throw std::runtime_error("Unknown command: " + command + " (use --help)");
    }
}

} // namespace openpad

int main(int argc, char** argv) {
    try {
        openpad::run(argc, argv);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "OpenPad: " << e.what() << '\n';
        return 1;
    }
}
