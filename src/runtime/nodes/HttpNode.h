#pragma once
#include "../core/GraphNode.h"
#include "../../network/HttpClient.h"
#include <future>
#include <memory>
#include <string>

/// 依赖 HttpClient（网络层），仅在本头文件中完成 HTTP 调用与输出。
class HttpNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Http";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        if (!ctx.http) {
            ctx.log_line("[Http] ERROR: HttpClient not set\n");
            ctx.set_out(0, "error");
            ctx.set_out(1, "");
            return;
        }
        std::string host = ctx.param("host", "api.github.com");
        std::string path = ctx.param("path", "/repos/slint-ui/slint");
        ctx.log_line(std::string("[Http] GET ") + host + path + "\n");
        auto promise = std::make_shared<std::promise<std::string>>();
        auto fut = promise->get_future();
        ctx.http->async_get(std::move(host), std::move(path), [promise](std::string result) {
            promise->set_value(std::move(result));
        });
        const std::string body = fut.get();
        ctx.log_line(std::string("[Http] done, len=") + std::to_string(body.size()) + "\n");
        ctx.set_out(0, "ok");
        ctx.set_out(1, body.size() > 80 ? body.substr(0, 80) : body);
    }
};
