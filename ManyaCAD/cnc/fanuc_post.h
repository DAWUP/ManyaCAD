#pragma once

#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <optional>
#include <algorithm>

namespace ManyaCAM {

    enum class MotionType {
        Rapid,
        Linear,
        ArcCW,
        ArcCCW
    };

    struct CLCommand {
        MotionType type = MotionType::Linear;
        double x_radius = 0.0;
        double z = 0.0;
        double arc_radius = 0.0;
        double feed = 0.0;
        std::string comment = "";
    };

    struct PostConfig {
        int program_number = 1;
        std::string program_comment = "MANYA CAD-CAM";
        int tool_number = 1;
        int tool_offset = 1;
        int max_spindle_rpm = 2500;
        int cutting_speed_vc = 180;
        bool use_constant_surface_speed = true;
        bool use_coolant = true;
        bool use_spaces = true;
        bool output_eob_semicolon = false;
        double safe_clearance_radial = 2.0;
        double safe_clearance_z = 2.0;
    };

    struct ModalState {
        std::optional<int> active_g_motion;
        std::optional<double> last_x_diam;
        std::optional<double> last_z;
        std::optional<double> last_feed;

        void Reset() {
            active_g_motion.reset();
            last_x_diam.reset();
            last_z.reset();
            last_feed.reset();
        }
    };

    class FanucTurnPostProcessor {
    public:
        explicit FanucTurnPostProcessor(const PostConfig& cfg = PostConfig())
            : config_(cfg) {
        }

        std::string GenerateProgram(const std::vector<CLCommand>& commands, double stock_diameter) {
            std::ostringstream out;
            state_.Reset();

            WriteHeader(out);
            WriteToolAndSpindle(out);

            if (!commands.empty()) {
                double safe_x_diam = stock_diameter + (config_.safe_clearance_radial * 2.0);
                double first_x_diam = commands.front().x_radius * 2.0;
                double start_x = std::max(safe_x_diam, first_x_diam);

                WriteLine(out, FormatGCode(0) + Sep() + FormatAxis("X", start_x) + Sep() + FormatAxis("Z", config_.safe_clearance_z));
                state_.active_g_motion = 0;
                state_.last_x_diam = start_x;
                state_.last_z = config_.safe_clearance_z;
            }

            for (const auto& cmd : commands) {
                ProcessCommand(out, cmd);
            }

            WriteFooter(out, stock_diameter);
            return out.str();
        }

        std::string GenerateG71RoughingCycle(
            const std::vector<CLCommand>& finish_contour,
            double stock_diameter,
            double depth_of_cut_radial,
            double retract_radial,
            double allowance_x_diam,
            double allowance_z,
            double rough_feed,
            double finish_feed,
            bool run_g70_finish = true
        ) {
            std::ostringstream out;
            state_.Reset();

            WriteHeader(out);
            WriteToolAndSpindle(out);

            double start_x_diam = stock_diameter + (config_.safe_clearance_radial * 2.0);
            double start_z = config_.safe_clearance_z;

            WriteLine(out, FormatGCode(0) + Sep() + FormatAxis("X", start_x_diam) + Sep() + FormatAxis("Z", start_z));
            WriteLine(out, "G71" + Sep() + FormatAxis("U", depth_of_cut_radial) + Sep() + FormatAxis("R", retract_radial));
            WriteLine(out, "G71" + Sep() + "P100" + Sep() + "Q200" + Sep() +
                FormatAxis("U", allowance_x_diam) + Sep() +
                FormatAxis("W", allowance_z) + Sep() +
                FormatAxis("F", rough_feed));

            state_.Reset();
            for (size_t i = 0; i < finish_contour.size(); ++i) {
                std::string prefix = "";
                if (i == 0) prefix = "N100" + Sep();
                else if (i + 1 == finish_contour.size()) prefix = "N200" + Sep();

                ProcessCommand(out, finish_contour[i], prefix);
            }

            if (run_g70_finish) {
                WriteLine(out, "G70" + Sep() + "P100" + Sep() + "Q200" + Sep() + FormatAxis("F", finish_feed));
            }

            WriteFooter(out, stock_diameter);
            return out.str();
        }

    private:
        PostConfig config_;
        ModalState state_;

        std::string Sep() const { return config_.use_spaces ? " " : ""; }

        std::string FormatCoord(double value) const {
            if (std::abs(value) < 1e-6) value = 0.0;
            std::ostringstream ss;
            ss << std::fixed << std::setprecision(3) << value;
            std::string str = ss.str();

            size_t dot_pos = str.find('.');
            if (dot_pos != std::string::npos) {
                size_t last_non_zero = str.find_last_not_of('0');
                if (last_non_zero == dot_pos) str = str.substr(0, dot_pos + 2);
                else str = str.substr(0, last_non_zero + 1);
            }
            return str;
        }

        std::string FormatAxis(const std::string& letter, double value) const { return letter + FormatCoord(value); }

        std::string FormatGCode(int code) const {
            std::ostringstream ss;
            ss << "G" << std::setw(2) << std::setfill('0') << code;
            return ss.str();
        }

        void WriteLine(std::ostringstream& out, const std::string& content, const std::string& comment = "") const {
            out << content;
            if (!comment.empty()) out << (content.empty() ? "" : " ") << "(" << comment << ")";
            if (config_.output_eob_semicolon) out << ";";
            out << "\n";
        }

        void WriteHeader(std::ostringstream& out) const {
            std::ostringstream prog;
            prog << "O" << std::setw(4) << std::setfill('0') << config_.program_number;
            WriteLine(out, prog.str(), config_.program_comment);
            WriteLine(out, "G21" + Sep() + "G40" + Sep() + "G99" + Sep() + "G18");
            WriteLine(out, "G28" + Sep() + "U0." + Sep() + "W0.");
        }

        void WriteToolAndSpindle(std::ostringstream& out) const {
            std::ostringstream tool;
            tool << "T" << std::setw(2) << std::setfill('0') << config_.tool_number
                << std::setw(2) << std::setfill('0') << config_.tool_offset;
            WriteLine(out, tool.str());

            if (config_.use_constant_surface_speed) {
                WriteLine(out, "G50" + Sep() + "S" + std::to_string(config_.max_spindle_rpm));
                WriteLine(out, "G96" + Sep() + "S" + std::to_string(config_.cutting_speed_vc) + Sep() + "M03");
            }
            else {
                WriteLine(out, "G97" + Sep() + "S" + std::to_string(config_.max_spindle_rpm) + Sep() + "M03");
            }

            if (config_.use_coolant) WriteLine(out, "M08");
        }

        void WriteFooter(std::ostringstream& out, double stock_diameter) const {
            double safe_x_diam = stock_diameter + (config_.safe_clearance_radial * 2.0);
            WriteLine(out, FormatGCode(0) + Sep() + FormatAxis("Z", config_.safe_clearance_z + 3.0));
            WriteLine(out, FormatAxis("X", safe_x_diam));

            if (config_.use_coolant) WriteLine(out, "M09");
            WriteLine(out, "M05");
            WriteLine(out, "G28" + Sep() + "U0." + Sep() + "W0.");
            WriteLine(out, "M30");
        }

        void ProcessCommand(std::ostringstream& out, const CLCommand& cmd, const std::string& line_prefix = "") {
            std::vector<std::string> tokens;
            int g_code = 0;
            switch (cmd.type) {
            case MotionType::Rapid:  g_code = 0; break;
            case MotionType::Linear: g_code = 1; break;
            case MotionType::ArcCW:  g_code = 2; break;
            case MotionType::ArcCCW: g_code = 3; break;
            }

            if (!state_.active_g_motion.has_value() || state_.active_g_motion.value() != g_code) {
                tokens.push_back(FormatGCode(g_code));
                state_.active_g_motion = g_code;
            }

            double target_x_diam = cmd.x_radius * 2.0;
            bool is_arc = (cmd.type == MotionType::ArcCW || cmd.type == MotionType::ArcCCW);

            if (is_arc || !state_.last_x_diam.has_value() || std::abs(target_x_diam - state_.last_x_diam.value()) > 1e-5) {
                tokens.push_back(FormatAxis("X", target_x_diam));
                state_.last_x_diam = target_x_diam;
            }

            if (is_arc || !state_.last_z.has_value() || std::abs(cmd.z - state_.last_z.value()) > 1e-5) {
                tokens.push_back(FormatAxis("Z", cmd.z));
                state_.last_z = cmd.z;
            }

            if (is_arc && cmd.arc_radius > 0.0) {
                tokens.push_back(FormatAxis("R", cmd.arc_radius));
            }

            if (cmd.type != MotionType::Rapid && cmd.feed > 0.0) {
                if (!state_.last_feed.has_value() || std::abs(cmd.feed - state_.last_feed.value()) > 1e-5) {
                    tokens.push_back(FormatAxis("F", cmd.feed));
                    state_.last_feed = cmd.feed;
                }
            }

            if (!tokens.empty() || !line_prefix.empty()) {
                std::string line = line_prefix;
                for (size_t i = 0; i < tokens.size(); ++i) {
                    if (i > 0) line += Sep();
                    line += tokens[i];
                }
                WriteLine(out, line, cmd.comment);
            }
        }
    };

} // namespace ManyaCAM
