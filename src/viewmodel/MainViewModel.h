class MainViewModel {
public:
    void run_graph(std::shared_ptr<MainWindow> ui) {

        Graph graph;

        auto n1 = std::make_shared<PrintNode>();
        n1->message = "开始执行";

        auto n2 = std::make_shared<DelayNode>();
        n2->ms = 2000;

        auto n3 = std::make_shared<PrintNode>();
        n3->message = "执行完成";

        n1->next = n2;
        n2->next = n3;

        graph.entry = n1;

        std::thread([ui, graph]() mutable {
            Engine engine;
            engine.run(graph);

            slint::invoke_from_event_loop([ui]() {
                ui->set_status_text("流程执行完成");
            });

        }).detach();
    }
};