#include <charconv>
#include <iostream>
#include <string_view>

#include "gateway/parser.hpp"
#include "gateway/replay_source.hpp"
#include "gateway/version.hpp"

int main(int argc, char** argv) {
	std::cout << "telemetry gateway " << gateway::version() << "\n";
	if (argc < 2) {
		std::cout << "usage: gateway <replay.bin> [bytes_per_second]\n";
		return 0;
	}

	auto data =  gateway::read_file(argv[1]);
	if (!data) {
		std::cerr << "cannot read " << argv[1] << "\n";
		return 1;
	}

	gateway::ReplayOptions options;
	options.chunk_size = 7;	// deliberately not a multiple of the 16-byte frame
	if (argc >= 3) {
		const std::string_view arg = argv[2];
		std::from_chars(arg.data(), arg.data() + arg.size(), options.bytes_per_second);
	}

	gateway::ReplaySource source(std::move(*data), options);
	gateway::FrameParser parser;
	std::uint8_t buf[64];
	std::size_t telemetry_count = 0;

	for (std::size_t n; (n = source.read(buf, sizeof buf)) > 0;) {
		for (const gateway::Frame& frame : parser.feed(buf, n)) {
			if (const auto t = gateway::decode_telemetry(frame)) {
				if (telemetry_count < 3) {
					std::cout << " seq=" << t->seq << " sensor=" << t->sensor
					 	             << " actuator=" << t->actuator << "\n";
				}
				++telemetry_count;
			}
		}
	}

	const gateway::ParserStats& s = parser.stats();
	std::cout << telemetry_count << " telemetry frames, " << s.crc_errors << " crc errors, "
		  << s.bad_length << " bad lengths, " << s.bytes_discarded << " bytes discarded\n";
	return 0;
}






