#include <iostream>
#include <thread>

#include <fcntl.h>
#include <unistd.h>

#include "macros/unwrap.hpp"
#include "util/argument-parser.hpp"
#include "util/charconv.hpp"
#include "util/hexdump.hpp"
#include "util/split.hpp"

namespace {
auto parse_response(const char command, const char arg, const std::array<char, 10> response) -> bool {
    switch(command) {
    case 'p': {
        switch(arg) {
        case 1:
            std::println("som power off");
            break;
        case 2:
            std::println("som power on");
            break;
        case 3:
            std::println("som reset");
            break;
        }
    } break;
    case 'f':
        switch(arg) {
        case 0:
            std::println("fw_string1 {}", response.data() + 0);
            break;
        case 1:
            std::println("fw_string2 {}", response.data() + 0);
            break;
        default:
            std::println("fw_version {}", response.data() + 0);
            break;
        }
        break;
    case 'q': {
        const auto volts      = int16_t(response[0] | response[1] << 8);
        const auto current    = int16_t(response[2] | response[3] << 8);
        const auto percentage = uint8_t(response[4]);
        std::println("query volts={}mV current={}mA percentage={}%", volts, current, percentage);
    } break;
    case 'v': {
        switch(arg) {
        case 0:
            const auto cell1_volts = uint16_t(response[0] | response[1] << 8);
            const auto cell2_volts = uint16_t(response[2] | response[3] << 8);
            std::println("volts cell1={}mV cell2={}mV", cell1_volts, cell2_volts);
            break;
        };
    } break;
    case 'c': {
        const auto accu = uint16_t(response[0] | response[1] << 8); // charge now
        const auto min  = uint16_t(response[2] | response[3] << 8);
        const auto max  = uint16_t(response[4] | response[5] << 8); // charge full
        std::println("calculated capacity accu={} min={} max={}", accu, min, max);
    } break;
    case 'b': {
        std::println("backlight");
    } break;
    default:
        std::println("unknown");
        break;
    }
    return true;
}
} // namespace

auto main(const int argc, const char* const* argv) -> int {
    auto delays = std::array{50, 50, 50};
    {
        auto parser = args::Parser();
        auto help   = false;
        parser.kwarg(&delays[0], {"-d0"}, "DELAY_MS", "delays[0]", {.state = args::State::DefaultValue});
        parser.kwarg(&delays[1], {"-d1"}, "DELAY_MS", "delays[1]", {.state = args::State::DefaultValue});
        parser.kwarg(&delays[2], {"-d2"}, "DELAY_MS", "delays[2]", {.state = args::State::DefaultValue});
        parser.kwflag(&help, {"-h", "--help"}, "print help message");
        if(!parser.parse(argc, argv) || help) {
            std::println("usage: cli {}", parser.get_help());
            return 0;
        }
    }

    const auto fd = open("/dev/spidev1.0", O_RDWR);
    ensure(fd >= 0);

    auto txbuf = std::array<char, 4>{0xb5};
    auto rxbuf = std::array<char, 10>{};

#define error_act goto loop
loop:
    std::print("> ");
    std::flush(std::cout);
    auto line = std::string();
    if(!std::getline(std::cin, line)) {
        return 0;
    }
    const auto elms = split_like_shell(line);
    if(elms.size() >= 1) {
        ensure_a(elms[0].size() == 1);
        txbuf[1] = elms[0][0];
        if(elms.size() >= 2) {
            unwrap_a(arg, from_chars<uint8_t>(elms[1]));
            txbuf[2] = arg;
        } else {
            txbuf[2] = 0;
        }
    } else {
        bail_a("no input");
    }
    dump_hex(txbuf);
    // retry:
    std::this_thread::sleep_for(std::chrono::milliseconds(delays[0]));
    ensure(write(fd, txbuf.data(), txbuf.size()) > 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(delays[1]));
    ensure(read(fd, rxbuf.data(), rxbuf.size()) > 0);
    dump_hex(rxbuf);
    std::this_thread::sleep_for(std::chrono::milliseconds(delays[2]));
    parse_response(txbuf[1], txbuf[2], rxbuf);
    goto loop;

    return 0;
}
