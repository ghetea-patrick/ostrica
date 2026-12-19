#pragma once

#include "storage.h"

namespace ostrica {
namespace editor {

enum class EditorControl : u8 { Print, Undo, Redo, Clear, Save, SaveQuit, DiscardQuit, Count, None = 255 };

EditorControl control(char key);
Status edit(const storage::Path& path);

}
}
