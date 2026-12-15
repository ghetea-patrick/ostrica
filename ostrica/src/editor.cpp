#include "editor.h"
#include "franca.h"
#include "io.h"
#include "kernel.h"
#include "pages.h"
#include "utility.h"
#include "workspace.h"
#include <string.h>

namespace ostrica {
namespace editor {

using namespace config;

namespace {

const char kEditorKeys[] PROGMEM = "ozyusqc";

static_assert(sizeof(kEditorKeys) - 1 == static_cast<u8>(EditorControl::Count), "editor table");

struct EditorState {
    u16 length = 0;
    u16 historyLength = 0;
    u16 insertedBreak = kNoOffset;
};

void printEditorControls() {
    for (u8 index = 0; index < static_cast<u8>(EditorControl::Count); ++index) {
        io::printChar('[');
        io::printChar('^');
        io::printChar(static_cast<char>(pgm_read_byte(kEditorKeys + index)));
        io::printChar(']');
    }
    io::newline();
}

u16 lineCount(const u8* data, u16 length) {
    u16 count = 0;
    for (u16 index = 0; index < length; ++index) {
        if (data[index] == '\n') ++count;
    }
    if (length && data[length - 1] != '\n') ++count;
    return count;
}

void printEditorLines(const u8* data, u16 length, u16 number = 0) {
    bool atStart = true;
    for (u16 index = 0; index < length; ++index) {
        if (atStart) io::numberedPrefix(number++);
        io::printChar(static_cast<char>(data[index]));
        atStart = data[index] == '\n';
    }
    if (length && !atStart) io::newline();
}

bool undoLine(EditorState& state) {
    if (!state.length) return false;
    u16 length = state.length;
    if (workspace[length - 1] == '\n') --length;
    while (length && workspace[length - 1] != '\n') --length;
    if (state.insertedBreak != kNoOffset && length == state.insertedBreak + 1) length = state.insertedBreak;
    state.length = length;
    return true;
}

bool redoLine(EditorState& state, u16* start) {
    if (!start || state.length >= state.historyLength) return false;
    *start = state.length;
    if (state.insertedBreak == state.length && workspace[state.length] == '\n') {
        ++state.length;
        *start = state.length;
    }
    while (state.length < state.historyLength && workspace[state.length++] != '\n') {}
    if (state.insertedBreak != kNoOffset && *start < state.insertedBreak &&
        state.length == state.insertedBreak + 1) {
        state.length = state.insertedBreak;
    }
    return true;
}

Status appendLine(EditorState& state, const char* text, u16 length) {
    if (!text && length) return Status::InvalidByte;
    bool needsBreak = state.length && workspace[state.length - 1] != '\n';
    u32 required = static_cast<u32>(state.length) + length + (needsBreak ? 2UL : 1UL);
    if (required > kMaxFileBytes) return Status::BufferFull;
    for (u16 index = 0; index < length; ++index) {
        u8 value = static_cast<u8>(text[index]);
        if (!utility::isTextByte(value) || value == '\n' || value == '\r') return Status::InvalidByte;
    }
    if (state.insertedBreak != kNoOffset && state.length <= state.insertedBreak) state.insertedBreak = kNoOffset;
    if (needsBreak) {
        state.insertedBreak = state.length;
        workspace[state.length++] = '\n';
    }
    if (length) memcpy(workspace + state.length, text, length);
    state.length = static_cast<u16>(state.length + length);
    workspace[state.length++] = '\n';
    state.historyLength = state.length;
    return Status::Ok;
}

EditorControl parseEditorControl(const char* line, u16 length) {
    if (!line || length != 2 || line[0] != '^') return EditorControl::None;
    return control(line[1]);
}

}

EditorControl control(char key) {
    for (u8 index = 0; index < static_cast<u8>(EditorControl::Count); ++index) {
        if (key == static_cast<char>(pgm_read_byte(kEditorKeys + index))) return static_cast<EditorControl>(index);
    }
    return EditorControl::None;
}

Status edit(const storage::Path& path) {
    EditorState state;
    storage::FileEntry existing;
    if (storage::findFile(path, existing)) {
        if (kernel::binaryInUse(existing.startPage)) {
            return Status::FileBusy;
        }
        if (!pages::readFile(existing, workspace, kMaxFileBytes, &state.length)) {
            return Status::IoError;
        }
        for (u16 index = 0; index < state.length; ++index) {
            if (!utility::isTextByte(workspace[index])) {
                return Status::NotText;
            }
        }
    }
    state.historyLength = state.length;
    io::separator();
    printEditorControls();
    printEditorLines(workspace, state.length);
    char line[kInputCapacity];
    bool done = false;
    while (!done) {
        io::numberedPrefix(lineCount(workspace, state.length));
        io::flush();
        u16 length = 0;
        Status status = io::readLine(line, sizeof(line), &length, io::InputMode::Editor);
        if (status != Status::Ok) {
            errors::emit(status);
            if (status == Status::IoError) break;
            continue;
        }
        EditorControl control = parseEditorControl(line, length);
        switch (control) {
            case EditorControl::Print:
                if (state.length) printEditorLines(workspace, state.length);
                else errors::emit(Status::Empty);
                break;
            case EditorControl::Undo:
                if (undoLine(state)) {
                    io::printChar('-');
                    io::newline();
                } else errors::emit(Status::Empty);
                break;
            case EditorControl::Redo: {
                u16 number = lineCount(workspace, state.length);
                u16 start = 0;
                if (redoLine(state, &start)) {
                    printEditorLines(workspace + start, state.length - start, number);
                } else errors::emit(Status::Empty);
                break;
            }
            case EditorControl::Clear:
                state.length = 0;
                io::printChar('-');
                io::newline();
                break;
            case EditorControl::Save:
            case EditorControl::SaveQuit:
                status = storage::writeFile(path, workspace, state.length);
                errors::emit(franca::receipt(status, '+', path.name));
                done = !storage::mounted() || (status == Status::Ok && control == EditorControl::SaveQuit);
                break;
            case EditorControl::DiscardQuit:
                done = true;
                break;
            case EditorControl::None:
                errors::emit(appendLine(state, line, length));
                break;
            default:
                errors::emit(Status::InvalidArgument);
                break;
        }
    }
    io::separator();
    return Status::Ok;
}

}
}
