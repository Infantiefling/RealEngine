#pragma once
#include <string>
namespace real
{
class EditorPanel {

    public:

        const std::string& GetName() const;

        virtual void Shutdown();
        virtual void Init();
        virtual void ResetInteraction();
        void Render(bool readOnly = false);

        explicit EditorPanel(const std::string& name);
        virtual ~EditorPanel() = default;


    protected:

        virtual void DrawContent() = 0;

    private:

        std::string m_Name;


};
};
