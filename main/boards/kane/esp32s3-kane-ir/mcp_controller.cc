#include <esp_log.h>

#include "ir_ac_controller.h"
#include "mcp_server.h"

#define TAG "KaneIrMCPController"

class MCPController {
public:
    MCPController() { RegisterMcpTools(); }

    void RegisterMcpTools() {
        auto& mcp_server = McpServer::GetInstance();
        ESP_LOGI(TAG, "开始注册红外空调MCP工具...");

        mcp_server.AddTool(
            "self.ac.set_power",
            "打开或关闭房间里的海尔空调。当用户想开空调或关空调时使用此工具。\n"
            "参数：\n"
            "   `power`: 布尔值，`true` 表示开机，`false` 表示关机\n"
            "返回值：\n"
            "   反馈状态信息，不需要确认，立即播报相关数据\n",
            PropertyList({
                Property("power", kPropertyTypeBoolean)
            }),
            [](const PropertyList& properties) -> ReturnValue {
                const bool on = properties["power"].value<bool>();
                const bool ok = IrAcController::GetInstance().SetPower(on);
                if (!ok) {
                    return "{\"success\": false, \"message\": \"红外发送失败\"}";
                }
                return on ? "{\"success\": true, \"message\": \"空调已开机\"}"
                          : "{\"success\": true, \"message\": \"空调已关机\"}";
            });

        mcp_server.AddTool(
            "self.ac.set_temperature",
            "设置海尔空调的目标温度。当用户想调高或调低空调温度时使用此工具。\n"
            "参数：\n"
            "   `temperature`: 目标温度，单位摄氏度，取值 16 到 30\n"
            "返回值：\n"
            "   反馈状态信息，不需要确认，立即播报相关数据\n",
            PropertyList({
                Property("temperature", kPropertyTypeInteger, 16, 30)
            }),
            [](const PropertyList& properties) -> ReturnValue {
                const int temperature = properties["temperature"].value<int>();
                auto& ac = IrAcController::GetInstance();
                if (!ac.SetTemperature(temperature)) {
                    return "{\"success\": false, \"message\": \"温度超出范围（16-30摄氏度）或红外发送失败\"}";
                }
                return std::string("{\"success\": true, \"message\": \"空调温度已设置为 ") +
                       std::to_string(ac.GetTemperature()) + " 摄氏度\"}";
            });

        mcp_server.AddTool(
            "self.ac.set_mode",
            "设置海尔空调的运行模式。当用户想切换制冷、制热、除湿、送风或自动模式时使用此工具。\n"
            "参数：\n"
            "   `mode`: 运行模式，可选值只有 `cool`（制冷）、`heat`（制热）、`dry`（除湿）、"
            "`fan`（送风）、`auto`（自动）\n"
            "返回值：\n"
            "   反馈状态信息，不需要确认，立即播报相关数据\n",
            PropertyList({
                Property("mode", kPropertyTypeString)
            }),
            [](const PropertyList& properties) -> ReturnValue {
                const auto mode = properties["mode"].value<std::string>();
                auto& ac = IrAcController::GetInstance();
                if (!ac.SetMode(mode.c_str())) {
                    return "{\"success\": false, \"message\": \"不支持的模式或红外发送失败\"}";
                }
                return std::string("{\"success\": true, \"message\": \"空调模式已设置为 ") +
                       ac.GetMode() + "\"}";
            });

        mcp_server.AddTool(
            "self.ac.set_fan",
            "设置海尔空调的风速。当用户想调整空调风力大小时使用此工具。\n"
            "参数：\n"
            "   `fan`: 风速，可选值只有 `high`（高风）、`medium`（中风）、`low`（低风）、"
            "`auto`（自动）\n"
            "返回值：\n"
            "   反馈状态信息，不需要确认，立即播报相关数据\n",
            PropertyList({
                Property("fan", kPropertyTypeString)
            }),
            [](const PropertyList& properties) -> ReturnValue {
                const auto fan = properties["fan"].value<std::string>();
                auto& ac = IrAcController::GetInstance();
                if (!ac.SetFan(fan.c_str())) {
                    return "{\"success\": false, \"message\": \"不支持的风速或红外发送失败\"}";
                }
                return std::string("{\"success\": true, \"message\": \"空调风速已设置为 ") +
                       ac.GetFan() + "\"}";
            });

        mcp_server.AddTool(
            "self.ac.get_status",
            "获取海尔空调当前状态。当用户询问空调当前的开关、温度、模式或风速时使用此工具。\n"
            "返回值：\n"
            "   反馈状态信息，不需要确认，立即播报相关数据\n",
            PropertyList(),
            [](const PropertyList&) -> ReturnValue {
                auto& ac = IrAcController::GetInstance();
                std::string status = "{\"success\": true, \"message\": \"空调当前状态：";
                status += ac.GetPower() ? "已开机" : "已关机";
                status += "，温度 ";
                status += std::to_string(ac.GetTemperature());
                status += " 摄氏度，模式 ";
                status += ac.GetMode();
                status += "，风速 ";
                status += ac.GetFan();
                status += "\"}";
                return status;
            });

        ESP_LOGI(TAG, "红外空调MCP工具注册完成");
    }
};

static MCPController* g_mcp_controller = nullptr;

void InitializeMCPController() {
    if (g_mcp_controller == nullptr) {
        g_mcp_controller = new MCPController();
        ESP_LOGI(TAG, "注册MCP工具");
    }
}
