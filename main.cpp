#include <iostream>
#include <queue>
#include <memory>

class Document {
private:
    std::string m_content;

public:
    Document() {}
    Document(std::string content) : m_content(std::move(content)) {}
    
    void insert(size_t pos, const std::string& str)
    {
        if (pos > m_content.size()) {
            throw std::out_of_range("insert: position is out of range");
        }
        m_content.insert(pos, str);
    };

    void erase(size_t pos, size_t count)
    {
        if (pos > m_content.size()) {
            throw std::out_of_range("erase: position is out of range");
        }
        m_content.erase(pos, count);
    };

    void replace(size_t pos, size_t count, const std::string& str)
    {
        if (pos > m_content.size()) {
            throw std::out_of_range("replace: position is out of range");
        }
        m_content.replace(pos, count, str);
    };

    const std::string& getText() const
    {
        return m_content;
    };

};

class Command {
public:
    virtual ~Command() = default;
    virtual void execute() = 0;
};

class InsertTextCommand : public Command {
    std::weak_ptr<Document> m_doc;
    std::string m_text;
    size_t m_position;
public:
    InsertTextCommand(std::shared_ptr<Document> doc,
                      std::string text,
                      size_t position)
    :   m_doc(doc),
        m_text(std::move(text)),
        m_position(position)
    {}
    
    void execute() override
    {
    auto doc = m_doc.lock();
    if (!doc) {
    std::cout << "Document no longer exists. Skipping.\n";
    return;
    }
    doc->insert(m_position, m_text);
    };
};

class EraseTextCommand : public Command {
    std::weak_ptr<Document> m_doc;
    size_t m_position;
    size_t m_count;

public:
    EraseTextCommand(std::shared_ptr<Document> doc,
                     size_t position,
                     size_t count)
        : m_doc(doc),
          m_position(position),
          m_count(count)
    {}

    void execute() override
    {
        auto doc = m_doc.lock();
        if (!doc) {
            std::cout << "Document no longer exists. Skipping.\n";
            return;
        }

        doc->erase(m_position, m_count);
    }
};

class ReplaceTextCommand : public Command {
    std::weak_ptr<Document> m_doc;
    size_t m_position;
    size_t m_count;
    std::string m_newText;

public:
    ReplaceTextCommand(std::shared_ptr<Document> doc,
                       size_t position,
                       size_t count,
                       std::string newText)
        : m_doc(doc),
          m_position(position),
          m_count(count),
          m_newText(std::move(newText))
    {}

    void execute() override
    {
        auto doc = m_doc.lock();
        if (!doc) {
            std::cout << "Document no longer exists. Skipping.\n";
            return;
        }

        doc->replace(m_position, m_count, m_newText);
    }
};

class CommandScheduler {
    std::queue<std::unique_ptr<Command>> m_pending;
public:
    void schedule(std::unique_ptr<Command> cmd)
    {
        m_pending.push(std::move(cmd));
    };
    void runAll()
    {
        while (!m_pending.empty()) {
            std::unique_ptr<Command> cmd = std::move(m_pending.front());
            m_pending.pop();
            if (cmd) {
                cmd->execute();
            }
        }
    };
    
};

int main() {

        auto doc1 = std::make_shared<Document>("Hello");
        auto doc2 = std::make_shared<Document>("World");

        CommandScheduler scheduler;

        std::cout << "Initial state:\n";
        std::cout << "doc1: \"" << doc1->getText() << "\"\n";
        std::cout << "doc2: \"" << doc2->getText() << "\"\n\n";

        scheduler.schedule(std::make_unique<InsertTextCommand>(doc1, " world", doc1->getText().size()));
        scheduler.schedule(std::make_unique<InsertTextCommand>(doc2, " framework", doc2->getText().size()));
        scheduler.schedule(std::make_unique<ReplaceTextCommand>(doc1, 6, 5, "C++"));


        {
            auto tempDoc = std::make_shared<Document>("Temporary document");
            scheduler.schedule(std::make_unique<ReplaceTextCommand>(tempDoc, 0, 9, "ShouldNotAppear"));
        }

        std::cout << "Running all commands...\n\n";
        scheduler.runAll();

        std::cout << "Final state:\n";
        std::cout << "doc1: \"" << doc1->getText() << "\"\n";
        std::cout << "doc2: \"" << doc2->getText() << "\"\n";
    
return 0;
}

