#include <Arduino.h>
#include <EEPROM.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <avr/pgmspace.h>

#if defined(__AVR__) && !defined(__AVR_ATmega328P__)
#error Ostrica requires the ATmega328P target
#endif

namespace ostrica
{

    using u8 = uint8_t;
    using u16 = uint16_t;
    using u32 = uint32_t;
    using s16 = int16_t;
    using s32 = int32_t;

    namespace config
    {

        constexpr u16 kEepromSize = 1024;
        constexpr u16 kPageSize = 4;
        constexpr u16 kPageCount = kEepromSize / kPageSize;
        constexpr u16 kMetadataBytes = 8;
        constexpr u16 kFirstDataPage = kMetadataBytes / kPageSize;
        constexpr u16 kReservedPage = kPageCount - 1;
        constexpr u16 kDataPageCount = kReservedPage - kFirstDataPage;
        constexpr u8 kHeaderPayloadBytes = 2;
        constexpr u8 kContinuationPayloadBytes = 3;
        constexpr u16 kMaxFileBytes = kHeaderPayloadBytes + (kDataPageCount - 1) * kContinuationPayloadBytes;
        constexpr u8 kErasedByte = 0xFF;
        constexpr u16 kNoOffset = 0xFFFF;
        constexpr u8 kSignatureFirst = 0x04;
        constexpr u8 kSignatureSecond = 0x03;
        constexpr u16 kSignatureFirstAddress = 0;
        constexpr u16 kSignatureSecondAddress = 1;
        constexpr u16 kWearCountAddress = 2;
        constexpr u16 kGhostStackAddress = 3;
        constexpr u8 kMaxGhostDirectories = 5;
        constexpr u8 kFileNamesPerDirectory = 26;
        constexpr u8 kDirectoryCount = 27;
        constexpr u32 kWearWarningLimit = 80000UL;
        constexpr u32 kWearPanicLimit = 100000UL;
        constexpr u32 kWearCountScale = 500UL;
        constexpr u8 kWearCountMaxUnits = kWearPanicLimit / kWearCountScale;
        constexpr u32 kWearReportScale = 100UL;
        constexpr u32 kCounterPanicLimit = 0xFFFFF000UL;
        constexpr u32 kSerialBaud = 115200UL;
        constexpr u16 kStartupDelayMs = 1500;
        constexpr u16 kInputCapacity = 96;
        constexpr u16 kSourceLineCapacity = 96;
        constexpr u8 kTokenCapacity = 16;
        constexpr u8 kPreviewLines = 3;
        constexpr u16 kPreviewBytes = 64;
        constexpr u8 kDumpRowBytes = 16;
        constexpr u8 kProcessInputCapacity = 5;
        constexpr u8 kPrintableMin = 32;
        constexpr u8 kPrintableMax = 126;
        constexpr u8 kProcessCount = 8;
        constexpr u8 kTimeQuantum = 16;
        constexpr u8 kInstructionBytes = 3;
        constexpr u8 kRegisterCount = 8;
        constexpr u8 kZeroRegister = kRegisterCount - 1;
        constexpr u8 kWritableRegisters = kZeroRegister;
        constexpr s32 kMinImmediate = -127;
        constexpr s32 kMaxImmediate = 127;
        constexpr s32 kImmediateBias = 127;
        constexpr u8 kRelativeImmediateOpcodeBias = 100;
        constexpr u8 kAbsoluteRegisterOpcodeBias = 150;
        constexpr u8 kAbsoluteImmediateOpcodeBias = 200;
        constexpr u8 kMaxAbsoluteImmediate = 254;
        constexpr u8 kDigitalPinMin = 2;
        constexpr u8 kDigitalPinMax = 19;
        constexpr u8 kAnalogChannelCount = 6;
        constexpr u8 kAnalogPinBase = 14;
        constexpr u8 kPwmMax = 255;

    }

    using namespace config;

    enum class Status : u8
    {
        Ok,
        Ready,
        Off,
        OnRequired,
        Empty,
        UnknownCommand,
        MissingArgument,
        ExtraArgument,
        InvalidArgument,
        SafeMode,
        BufferFull,
        InvalidByte,
        NotText,
        InvalidPath,
        DirectoryNotFound,
        DirectoryExists,
        DirectoryNotEmpty,
        DirectoryProtected,
        FileNotFound,
        FileExists,
        FileBusy,
        SamePath,
        GhostFull,
        StorageFull,
        StorageFragmented,
        IoError,
        AssemblySyntax,
        UnknownOpcode,
        OperandCount,
        InvalidOperand,
        EmptySource,
        InvalidBinary,
        ProcessTableFull,
        ProcessNotFound,
        ProcessDead,
        InvalidSignal,
        WearWarning,
        WearExhausted,
        TickExhausted,
        TimeExhausted,
        Count
    };

    enum class Command : u8
    {
        Help,
        Version,
        Uptime,
        WriteCount,
        WorkingDirectory,
        ChangeDirectory,
        List,
        MakeDirectory,
        Touch,
        Edit,
        Cat,
        Less,
        Move,
        Copy,
        Remove,
        Echo,
        DiskFree,
        DiskDump,
        NewSystem,
        Program,
        Go,
        Zen,
        Processes,
        ProcessInfo,
        Exit,
        Kill,
        Signal,
        On,
        Off,
        Count,
        Empty = 254,
        Unknown = 255
    };

    enum class Opcode : u8
    {
        ExitSuccess,
        ExitFailure,
        Nop,
        IfNonzero,
        ZeroEqual,
        Equal,
        BiggerEqual,
        SmallerEqual,
        BiggerThan,
        SmallerThan,
        NotEqual,
        Jump,
        Add,
        Subtract,
        Multiply,
        Divide,
        Modulo,
        And,
        Or,
        Xor,
        Not,
        Increment,
        Decrement,
        Zero,
        Copy,
        Input,
        Output,
        High,
        Low,
        Receive,
        Transmit,
        DigitalInput,
        AnalogInput,
        Pwm,
        Count
    };

    enum class VmExit : s16
    {
        Success = 0,
        FetchFailure = -1,
        InvalidOpcode = -2,
        InvalidBranch = -3,
        DivisionByZero = -4,
        ModuloByZero = -5,
        ExplicitFailure = -6,
        ReservedImmediate = -7,
        InvalidPin = -8,
        Killed = -9,
        InvalidRegister = -10,
        InvalidPwmDuty = -11,
        MalformedEncoding = -12,
        InputCancelled = -13,
        Terminated = -15
    };

    enum class InputMode : u8
    {
        Shell,
        Editor,
        Process
    };
    enum class DispatchResult : u8
    {
        ScheduleNext,
        SliceExecuted
    };

    enum class EditorControl : u8
    {
        Print,
        Undo,
        Redo,
        Clear,
        Save,
        SaveQuit,
        DiscardQuit,
        Count,
        None = 255
    };

    namespace strings
    {

        const char kVersion[] PROGMEM = "1.0.0";
        const char kHello[] PROGMEM = "𝒽ℯ𝓁𝓁ℴ";
        const char kSeparator[] PROGMEM = "........................";
        const char kPanicSeparator[] PROGMEM = "!!!!!!!!!!!!!!!!!!!!!!!!";
        const char kErrorUnderline[] PROGMEM = "^^^^^^^^^^^^^^^^^^^^^^^^";
        const char kColumnSeparator[] PROGMEM = " | ";
        const char kInputPrompt[] PROGMEM = "> ";
        const char kOutputPrompt[] PROGMEM = ": ";
        const char kHexEscape[] PROGMEM = "\\x";
        const char kBackspace[] PROGMEM = "\b \b";
        const char kHexDigits[] PROGMEM = "0123456789ABCDEF";
        const char kEditorKeys[] PROGMEM = "ozyusqx";
        const char kRegisterNames[] PROGMEM = "FSTQCXHO";
        const char kStorageSize[] PROGMEM = "eep";
        const char kStorageSignature[] PROGMEM = "sig";
        const char kFileCount[] PROGMEM = "fil";
        const char kDirectoryCountLabel[] PROGMEM = "dir";
        const char kLivePages[] PROGMEM = "use";
        const char kLargestExtent[] PROGMEM = "max";
        const char kFreePages[] PROGMEM = "fre";

        const char kStatusCodes[][4] PROGMEM = {
            "", "rdy", "off", "onr", "emp",
            "unk", "mis", "ext", "arg",
            "saf", "buf", "chr", "txt",
            "ivp", "dnf", "dex", "dne", "dpr",
            "fnf", "fex", "fbu", "sam", "gfu", "sfu", "frg", "eio",
            "asm", "opc", "ocn", "opr", "src",
            "biv", "ptf", "pfn", "pde", "sig",
            "ewr", "ege", "tke", "mse"};

        const char kCommandNames[][3] PROGMEM = {
            "hl", "vr", "ut", "wc", "wd", "cd", "ls", "mk", "tc", "ed", "ct", "le",
            "mv", "cp", "rm", "ec", "df", "ds", "ns", "pg", "go", "zn", "ps", "pi", "ex",
            "kl", "sg", "on", "of"};

        const char kOpcodeNames[][3] PROGMEM = {
            "GG", "NN", "EZ", "IF", "ZQ", "EQ", "BQ", "SQ", "BT", "ST", "NE", "JU",
            "AD", "SB", "ML", "DV", "MO", "AN", "OR", "XR", "NO", "PP", "DD", "ZZ",
            "CC", "II", "OO", "HI", "LO", "RX", "TX", "DI", "AI", "PW"};

        static_assert(sizeof(kStatusCodes) / sizeof(kStatusCodes[0]) == static_cast<u8>(Status::Count), "status table");
        static_assert(sizeof(kCommandNames) / sizeof(kCommandNames[0]) == static_cast<u8>(Command::Count), "command table");
        static_assert(sizeof(kOpcodeNames) / sizeof(kOpcodeNames[0]) == static_cast<u8>(Opcode::Count), "opcode table");
        static_assert(sizeof(kRegisterNames) - 1 == kRegisterCount, "register table");
        static_assert(sizeof(kEditorKeys) - 1 == static_cast<u8>(EditorControl::Count), "editor table");
        static_assert(sizeof(kSeparator) == 25 && sizeof(kPanicSeparator) == 25 && sizeof(kErrorUnderline) == 25, "separator width");
        static_assert(kMaxFileBytes == 758 && kGhostStackAddress + kMaxGhostDirectories == kMetadataBytes, "storage geometry");
        static_assert(kWearPanicLimit / kWearCountScale <= kMaxAbsoluteImmediate, "wear encoding");
        static_assert(kAbsoluteImmediateOpcodeBias + static_cast<u8>(Opcode::Jump) < kErasedByte, "branch encoding");

        EditorControl editorControl(char key)
        {
            for (u8 index = 0; index < static_cast<u8>(EditorControl::Count); ++index)
            {
                if (key == static_cast<char>(pgm_read_byte(kEditorKeys + index)))
                    return static_cast<EditorControl>(index);
            }
            return EditorControl::None;
        }

    }

    u8 workspace[kMaxFileBytes];

    namespace system
    {
        [[noreturn]] void kernelPanic(Status status);
        void updateClock();
    }

    namespace kernel
    {
        bool binaryInUse(u16 page);
    }

    namespace driver
    {

        u32 writeCount = 0;
        u32 reservedThrough = 0;
        bool wearTracking = false;
        bool wearWarningPending = false;
        bool wearWarningIssued = false;

        bool readByte(u16 address, u8 *value)
        {
            if (!value || address >= kEepromSize)
                return false;
            *value = EEPROM.read(address);
            return true;
        }

        void rawWriteByte(u16 address, u8 value)
        {
            if (address < kEepromSize && EEPROM.read(address) != value)
                EEPROM.write(address, value);
        }

        void reserveWriteCount(u32 count)
        {
            if (count <= reservedThrough)
                return;
            u32 units = (count + kWearCountScale - 1UL) / kWearCountScale;
            if (units > kWearCountMaxUnits)
                units = kWearCountMaxUnits;
            rawWriteByte(kWearCountAddress, static_cast<u8>(units));
            reservedThrough = units * kWearCountScale;
        }

        bool writeByte(u16 address, u8 value)
        {
            if (address >= kEepromSize || (wearTracking && address == kWearCountAddress))
                return false;
            if (EEPROM.read(address) == value)
                return true;
            if (wearTracking)
            {
                if (writeCount >= kWearPanicLimit)
                    system::kernelPanic(Status::WearExhausted);
                reserveWriteCount(writeCount + 1UL);
            }
            EEPROM.write(address, value);
            if (wearTracking)
            {
                ++writeCount;
                if (!wearWarningIssued && writeCount >= kWearWarningLimit)
                {
                    wearWarningPending = true;
                    wearWarningIssued = true;
                }
                if (writeCount >= kWearPanicLimit)
                    system::kernelPanic(Status::WearExhausted);
            }
            return true;
        }

        bool loadWriteCount()
        {
            u8 units = EEPROM.read(kWearCountAddress);
            if (units > kWearCountMaxUnits)
                return false;
            writeCount = static_cast<u32>(units) * kWearCountScale;
            reservedThrough = writeCount;
            wearWarningPending = writeCount >= kWearWarningLimit;
            wearWarningIssued = wearWarningPending;
            wearTracking = true;
            if (writeCount >= kWearPanicLimit)
                system::kernelPanic(Status::WearExhausted);
            return true;
        }

        void setWearTracking(bool enabled)
        {
            wearTracking = enabled;
            if (!enabled)
                wearWarningPending = false;
        }

        void checkpoint()
        {
            if (wearTracking)
                reserveWriteCount(writeCount);
        }

        void resetWriteCount()
        {
            wearTracking = false;
            rawWriteByte(kWearCountAddress, 0);
            writeCount = 0;
            reservedThrough = 0;
            wearWarningPending = false;
            wearWarningIssued = false;
        }

        bool takeWearWarning()
        {
            bool pending = wearWarningPending;
            wearWarningPending = false;
            return pending;
        }

        u32 millis()
        {
            return static_cast<u32>(::millis());
        }

        bool isDigitalPin(u16 pin)
        {
            return pin >= kDigitalPinMin && pin <= kDigitalPinMax;
        }

        bool isAnalogPin(u16 pin)
        {
            return pin < kAnalogChannelCount || (pin >= kAnalogPinBase && pin < kAnalogPinBase + kAnalogChannelCount);
        }

        bool isPwmPin(u16 pin)
        {
            switch (pin)
            {
            case 3:
            case 5:
            case 6:
            case 9:
            case 10:
            case 11:
                return true;
            default:
                return false;
            }
        }

        void writeDigital(u8 pin, bool high)
        {
            ::pinMode(pin, OUTPUT);
            ::digitalWrite(pin, high ? HIGH : LOW);
        }

        u16 readDigital(u8 pin)
        {
            ::pinMode(pin, INPUT);
            return static_cast<u16>(::digitalRead(pin));
        }

        u16 readAnalog(u8 pin)
        {
            u8 channel = pin < kAnalogChannelCount ? pin : static_cast<u8>(pin - kAnalogPinBase);
            ::pinMode(static_cast<u8>(kAnalogPinBase + channel), INPUT);
            return static_cast<u16>(::analogRead(channel));
        }

        void writePwm(u8 pin, u8 value)
        {
            ::pinMode(pin, OUTPUT);
            ::analogWrite(pin, value);
        }

        [[noreturn]] void halt()
        {
            for (;;)
            {
            }
        }

    }

    namespace io
    {

        bool skipLf = false;

        void print(const char *text)
        {
            if (text)
                Serial.print(text);
        }

        void printFlash(PGM_P text)
        {
            if (text)
                Serial.print(reinterpret_cast<const __FlashStringHelper *>(text));
        }

        void printChar(char value)
        {
            Serial.write(static_cast<u8>(value));
        }

        void writeBytes(const u8 *data, u16 length)
        {
            if (data && length)
                Serial.write(data, length);
        }

        void newline()
        {
            Serial.println();
        }

        void printLine(const char *text)
        {
            print(text);
            newline();
        }

        void printFlashLine(PGM_P text)
        {
            printFlash(text);
            newline();
        }

        void flush()
        {
            Serial.flush();
        }

        void printUnsigned(u32 value)
        {
            Serial.print(static_cast<unsigned long>(value));
        }

        void printSigned(s32 value)
        {
            Serial.print(static_cast<long>(value));
        }

        void printHex(u32 value, u8 digits)
        {
            if (digits > 8)
                return;
            while (digits)
            {
                u8 shift = static_cast<u8>((--digits) * 4);
                Serial.write(pgm_read_byte(strings::kHexDigits + ((value >> shift) & 0x0F)));
            }
        }

        void separator()
        {
            printFlashLine(strings::kSeparator);
        }

        void numberedPrefix(u16 number)
        {
            printChar('#');
            if (number < 10)
                printChar('0');
            printUnsigned(number);
            printFlash(strings::kColumnSeparator);
        }

        void emitStatus(Status status)
        {
            if (status == Status::Ok)
                return;
            u8 index = static_cast<u8>(status);
            if (index >= static_cast<u8>(Status::Count))
                index = static_cast<u8>(Status::IoError);
            printChar('@');
            printFlashLine(strings::kStatusCodes[index]);
        }

        void emitName(char operation, u8 name)
        {
            printChar(operation);
            printChar(static_cast<char>(name));
            newline();
        }

        Status readLine(char *buffer, u16 capacity, u16 *length, InputMode mode = InputMode::Shell)
        {
            if (!buffer || !length || capacity < 2)
                return Status::IoError;
            u16 count = 0;
            bool overflow = false;
            bool invalid = false;
            for (;;)
            {
                while (!Serial.available())
                    system::updateClock();
                int value = Serial.read();
                if (value < 0)
                    continue;
                if (skipLf)
                {
                    skipLf = false;
                    if (value == '\n')
                        continue;
                }
                if (value == '\r' || value == '\n')
                {
                    skipLf = value == '\r';
                    newline();
                    break;
                }
                if (value == 8 || value == 127)
                {
                    if (count)
                    {
                        --count;
                        printFlash(strings::kBackspace);
                    }
                    continue;
                }
                if (mode != InputMode::Shell && !count && !overflow && !invalid && capacity >= 3 && value >= 1 && value <= 26)
                {
                    char key = static_cast<char>('a' + value - 1);
                    if ((mode == InputMode::Editor && strings::editorControl(key) != EditorControl::None) ||
                        (mode == InputMode::Process && key == 'x'))
                    {
                        buffer[count++] = '^';
                        buffer[count++] = key;
                        writeBytes(reinterpret_cast<const u8 *>(buffer), count);
                        newline();
                        break;
                    }
                }
                if ((value < kPrintableMin && value != '\t') || value >= kErasedByte ||
                    (mode == InputMode::Process && value > kPrintableMax))
                {
                    invalid = true;
                    continue;
                }
                if (count + 1 >= capacity)
                {
                    overflow = true;
                    continue;
                }
                buffer[count++] = static_cast<char>(value);
                printChar(static_cast<char>(value));
            }
            buffer[count] = 0;
            *length = count;
            if (overflow)
                return Status::BufferFull;
            if (invalid)
                return Status::InvalidByte;
            return Status::Ok;
        }

    }

    namespace utility
    {

        bool isLowerLetter(char value)
        {
            return value >= 'a' && value <= 'z';
        }

        bool isUpperLetter(char value)
        {
            return value >= 'A' && value <= 'Z';
        }

        bool isDirectoryChar(char value)
        {
            return value == '~' || isUpperLetter(value);
        }

        bool isSpace(char value)
        {
            return value == ' ' || value == '\t';
        }

        bool isTextByte(u8 value)
        {
            return value == '\n' || value == '\r' || value == '\t' || (value >= kPrintableMin && value != 127 && value != kErasedByte);
        }

        char *trim(char *text)
        {
            if (!text)
                return nullptr;
            while (isSpace(*text))
                ++text;
            size_t length = strlen(text);
            while (length && isSpace(text[length - 1]))
                text[--length] = 0;
            return text;
        }

        char *takeToken(char *&cursor)
        {
            if (!cursor)
                return nullptr;
            while (isSpace(*cursor))
                ++cursor;
            if (!*cursor)
                return nullptr;
            char *token = cursor;
            while (*cursor && !isSpace(*cursor))
                ++cursor;
            if (*cursor)
                *cursor++ = 0;
            while (isSpace(*cursor))
                ++cursor;
            return token;
        }

        bool equalsFlash(const char *text, PGM_P flashText)
        {
            if (!text || !flashText)
                return false;
            while (*text)
            {
                if (static_cast<u8>(*text++) != pgm_read_byte(flashText++))
                    return false;
            }
            return pgm_read_byte(flashText) == 0;
        }

        bool parseUnsigned(const char *text, u32 maximum, u32 *value)
        {
            if (!text || !*text || !value)
                return false;
            u32 result = 0;
            for (; *text; ++text)
            {
                if (*text < '0' || *text > '9')
                    return false;
                u8 digit = static_cast<u8>(*text - '0');
                if (digit > maximum || result > (maximum - digit) / 10UL)
                    return false;
                result = result * 10UL + digit;
            }
            *value = result;
            return true;
        }

        bool parseImmediate(const char *text, s32 *value)
        {
            if (!text || !*text || !value)
                return false;
            char *end = nullptr;
            long parsed = strtol(text, &end, 0);
            if (end == text || *end || parsed < kMinImmediate || parsed > kMaxImmediate)
                return false;
            *value = static_cast<s32>(parsed);
            return true;
        }

        s32 signedWord(u16 value)
        {
            return value <= 0x7FFFU ? static_cast<s32>(value) : static_cast<s32>(value) - 65536L;
        }

        u8 directoryIndex(u8 directory)
        {
            return directory == '~' ? kDirectoryCount - 1 : static_cast<u8>(directory - 'A');
        }

        u8 countBits(u32 value)
        {
            u8 count = 0;
            while (value)
            {
                value &= value - 1UL;
                ++count;
            }
            return count;
        }

    }

    namespace storage
    {

        struct FileEntry
        {
            u8 parent = 0;
            u8 name = 0;
            u16 startPage = 0;
            u16 pages = 0;
            u16 length = 0;
        };

        u16 fileCount = 0;
        u16 livePageCount = 0;
        u16 endPage = kFirstDataPage;
        bool mounted = false;

        bool readPage(u16 page, u8 *bytes)
        {
            if (!bytes || page >= kPageCount)
                return false;
            for (u8 index = 0; index < kPageSize; ++index)
            {
                if (!driver::readByte(static_cast<u16>(page * kPageSize + index), bytes + index))
                    return false;
            }
            return true;
        }

        bool writePage(u16 page, const u8 *bytes)
        {
            if (!bytes || page < kFirstDataPage || page >= kReservedPage)
                return false;
            for (u8 index = 0; index < kPageSize; ++index)
            {
                if (!driver::writeByte(static_cast<u16>(page * kPageSize + index), bytes[index]))
                    return false;
            }
            return true;
        }

        bool isFreePage(u16 page)
        {
            u8 bytes[kPageSize];
            if (!readPage(page, bytes))
                return false;
            for (u8 index = 0; index < kPageSize; ++index)
            {
                if (bytes[index] != kErasedByte)
                    return false;
            }
            return true;
        }

        bool isFreeRange(u16 startPage, u16 pages)
        {
            if (startPage < kFirstDataPage || static_cast<u32>(startPage) + pages > kReservedPage)
                return false;
            for (u16 index = 0; index < pages; ++index)
            {
                if (!isFreePage(static_cast<u16>(startPage + index)))
                    return false;
            }
            return true;
        }

        bool readGhostStack(u8 *stack, u8 *count)
        {
            if (!stack || !count)
                return false;
            *count = 0;
            bool emptySeen = false;
            for (u8 index = 0; index < kMaxGhostDirectories; ++index)
            {
                u8 value = 0;
                if (!driver::readByte(kGhostStackAddress + index, &value))
                    return false;
                stack[index] = value;
                if (value == kErasedByte)
                {
                    emptySeen = true;
                    continue;
                }
                if (emptySeen || !utility::isDirectoryChar(static_cast<char>(value)))
                    return false;
                for (u8 prior = 0; prior < index; ++prior)
                {
                    if (stack[prior] == value)
                        return false;
                }
                ++*count;
            }
            return true;
        }

        bool writeGhostStack(const u8 *stack, u8 count)
        {
            if (!stack || count > kMaxGhostDirectories)
                return false;
            for (u8 index = 0; index < kMaxGhostDirectories; ++index)
            {
                if (!driver::writeByte(kGhostStackAddress + index, index < count ? stack[index] : kErasedByte))
                    return false;
            }
            return true;
        }

        bool removeGhostDirectory(u8 directory)
        {
            u8 stack[kMaxGhostDirectories];
            u8 count = 0;
            if (!readGhostStack(stack, &count))
                return false;
            for (u8 index = 0; index < count; ++index)
            {
                if (stack[index] != directory)
                    continue;
                for (u8 next = index + 1; next < count; ++next)
                    stack[next - 1] = stack[next];
                return writeGhostStack(stack, static_cast<u8>(count - 1));
            }
            return true;
        }

        bool validPayload(const u8 *data, u16 length)
        {
            if (!data && length)
                return false;
            for (u16 index = 0; index < length; ++index)
            {
                if (data[index] == kErasedByte)
                    return false;
            }
            return true;
        }

        u16 pagesForLength(u16 length)
        {
            if (length <= kHeaderPayloadBytes)
                return 1;
            return static_cast<u16>(1 + (length - kHeaderPayloadBytes + kContinuationPayloadBytes - 1) / kContinuationPayloadBytes);
        }

        bool payloadAddress(u16 startPage, u16 index, u16 *address)
        {
            if (!address || startPage < kFirstDataPage || startPage >= kReservedPage || index >= kMaxFileBytes)
                return false;
            u16 page = startPage;
            u8 slot = static_cast<u8>(kPageSize - kHeaderPayloadBytes + index);
            if (index >= kHeaderPayloadBytes)
            {
                u16 offset = static_cast<u16>(index - kHeaderPayloadBytes);
                page = static_cast<u16>(startPage + 1 + offset / kContinuationPayloadBytes);
                slot = static_cast<u8>(1 + offset % kContinuationPayloadBytes);
            }
            if (page >= kReservedPage)
                return false;
            *address = static_cast<u16>(page * kPageSize + slot);
            return true;
        }

        bool readProgramByte(u16 startPage, u16 index, u8 *value)
        {
            u16 address = 0;
            return payloadAddress(startPage, index, &address) && driver::readByte(address, value);
        }

        bool readFileByte(const FileEntry &entry, u16 index, u8 *value)
        {
            return index < entry.length && readProgramByte(entry.startPage, index, value);
        }

        bool readFile(const FileEntry &entry, u8 *data, u16 capacity, u16 *length)
        {
            if (!data || !length || entry.length > capacity)
                return false;
            for (u16 index = 0; index < entry.length; ++index)
            {
                if (!readFileByte(entry, index, data + index))
                    return false;
            }
            *length = entry.length;
            return true;
        }

        bool readEntry(u16 startPage, FileEntry *entry, u16 *nextPage)
        {
            if (!entry || !nextPage || startPage < kFirstDataPage || startPage >= kReservedPage)
                return false;
            u8 bytes[kPageSize];
            if (!readPage(startPage, bytes))
                return false;
            if (!utility::isDirectoryChar(static_cast<char>(bytes[0])) || !utility::isLowerLetter(static_cast<char>(bytes[1])))
                return false;
            entry->parent = bytes[0];
            entry->name = bytes[1];
            entry->startPage = startPage;
            entry->length = 0;
            bool padding = false;
            u16 cursor = startPage;
            for (;;)
            {
                u8 firstSlot = cursor == startPage ? static_cast<u8>(kPageSize - kHeaderPayloadBytes) : 1;
                for (u8 slot = firstSlot; slot < kPageSize; ++slot)
                {
                    if (bytes[slot] == kErasedByte)
                        padding = true;
                    else
                    {
                        if (padding)
                            return false;
                        ++entry->length;
                    }
                }
                ++cursor;
                if (cursor >= kReservedPage)
                    break;
                if (!readPage(cursor, bytes))
                    return false;
                if (bytes[0] != kErasedByte || bytes[1] == kErasedByte)
                    break;
            }
            entry->pages = static_cast<u16>(cursor - startPage);
            if (entry->length > kMaxFileBytes || pagesForLength(entry->length) != entry->pages)
                return false;
            *nextPage = cursor;
            return true;
        }

        bool scan()
        {
            mounted = false;
            fileCount = 0;
            livePageCount = 0;
            endPage = kFirstDataPage;
            u8 ghostStack[kMaxGhostDirectories];
            u8 ghostCount = 0;
            if (!readGhostStack(ghostStack, &ghostCount) || !isFreePage(kReservedPage))
                return false;
            u8 seen[(kDirectoryCount * kFileNamesPerDirectory + 7) / 8] = {};
            u16 page = kFirstDataPage;
            while (page < kReservedPage)
            {
                if (isFreePage(page))
                {
                    ++page;
                    continue;
                }
                FileEntry entry;
                u16 nextPage = 0;
                if (!readEntry(page, &entry, &nextPage))
                    return false;
                for (u8 index = 0; index < ghostCount; ++index)
                {
                    if (ghostStack[index] == entry.parent)
                        return false;
                }
                u16 key = static_cast<u16>(utility::directoryIndex(entry.parent) * kFileNamesPerDirectory + entry.name - 'a');
                u8 mask = static_cast<u8>(1U << (key % 8));
                if (seen[key / 8] & mask)
                    return false;
                seen[key / 8] |= mask;
                ++fileCount;
                livePageCount = static_cast<u16>(livePageCount + entry.pages);
                endPage = nextPage;
                page = nextPage;
            }
            mounted = true;
            return true;
        }

        bool nextFile(u16 &cursor, FileEntry *entry)
        {
            if (!mounted || !entry || cursor < kFirstDataPage)
                return false;
            while (cursor < endPage && isFreePage(cursor))
                ++cursor;
            if (cursor >= endPage)
                return false;
            u16 nextPage = 0;
            if (!readEntry(cursor, entry, &nextPage))
                return false;
            cursor = nextPage;
            return true;
        }

        bool findFile(u8 parent, u8 name, FileEntry *result)
        {
            if (!result)
                return false;
            u16 cursor = kFirstDataPage;
            FileEntry entry;
            while (nextFile(cursor, &entry))
            {
                if (entry.parent == parent && entry.name == name)
                {
                    *result = entry;
                    return true;
                }
            }
            return false;
        }

        u32 fileMask(u8 directory)
        {
            u32 mask = 0;
            u16 cursor = kFirstDataPage;
            FileEntry entry;
            while (nextFile(cursor, &entry))
            {
                if (entry.parent == directory)
                    mask |= 1UL << (entry.name - 'a');
            }
            return mask;
        }

        u32 directoryMask()
        {
            u32 mask = 1UL << (kDirectoryCount - 1);
            if (!mounted)
                return mask;
            u8 stack[kMaxGhostDirectories];
            u8 count = 0;
            if (readGhostStack(stack, &count))
            {
                for (u8 index = 0; index < count; ++index)
                    mask |= 1UL << utility::directoryIndex(stack[index]);
            }
            u16 cursor = kFirstDataPage;
            FileEntry entry;
            while (nextFile(cursor, &entry))
                mask |= 1UL << utility::directoryIndex(entry.parent);
            return mask;
        }

        bool directoryExists(u8 directory)
        {
            if (directory == '~')
                return true;
            if (!mounted || !utility::isUpperLetter(static_cast<char>(directory)))
                return false;
            u8 stack[kMaxGhostDirectories];
            u8 count = 0;
            if (readGhostStack(stack, &count))
            {
                for (u8 index = 0; index < count; ++index)
                {
                    if (stack[index] == directory)
                        return true;
                }
            }
            return fileMask(directory) != 0;
        }

        u16 freePageCount()
        {
            return static_cast<u16>(kDataPageCount - livePageCount);
        }

        u16 largestFreeRun()
        {
            u16 largest = 0;
            u16 run = 0;
            for (u16 page = kFirstDataPage; page < kReservedPage; ++page)
            {
                if (isFreePage(page))
                {
                    ++run;
                    if (run > largest)
                        largest = run;
                }
                else
                    run = 0;
            }
            return largest;
        }

        bool findAllocation(u16 needed, u16 *startPage)
        {
            if (!needed || !startPage || needed > kDataPageCount)
                return false;
            u16 run = 0;
            for (u16 page = kFirstDataPage; page < kReservedPage; ++page)
            {
                run = isFreePage(page) ? static_cast<u16>(run + 1) : 0;
                if (run == needed)
                {
                    *startPage = static_cast<u16>(page + 1 - run);
                    return true;
                }
            }
            return false;
        }

        bool eraseRegion(u16 startPage, u16 pages)
        {
            if (startPage < kFirstDataPage || static_cast<u32>(startPage) + pages > kReservedPage)
                return false;
            const u8 erased[kPageSize] = {kErasedByte, kErasedByte, kErasedByte, kErasedByte};
            for (u16 index = 0; index < pages; ++index)
            {
                if (!writePage(static_cast<u16>(startPage + index), erased))
                    return false;
            }
            return true;
        }

        bool writeRecord(u16 startPage, u16 allocationPages, u8 parent, u8 name, const u8 *data, u16 length)
        {
            if (length > kMaxFileBytes || !validPayload(data, length))
                return false;
            u16 required = pagesForLength(length);
            if (required > allocationPages || startPage < kFirstDataPage || static_cast<u32>(startPage) + allocationPages > kReservedPage)
                return false;
            u16 consumed = 0;
            for (u16 page = 0; page < required; ++page)
            {
                u8 bytes[kPageSize];
                u8 firstSlot = 1;
                if (!page)
                {
                    bytes[0] = parent;
                    bytes[1] = name;
                    firstSlot = static_cast<u8>(kPageSize - kHeaderPayloadBytes);
                }
                else
                    bytes[0] = kErasedByte;
                for (u8 slot = firstSlot; slot < kPageSize; ++slot)
                    bytes[slot] = consumed < length ? data[consumed++] : kErasedByte;
                if (!writePage(static_cast<u16>(startPage + page), bytes))
                    return false;
            }
            return eraseRegion(static_cast<u16>(startPage + required), static_cast<u16>(allocationPages - required));
        }

        Status mutationFailed()
        {
            mounted = false;
            driver::setWearTracking(false);
            return Status::IoError;
        }

        Status finishMutation()
        {
            return scan() ? Status::Ok : mutationFailed();
        }

        bool format()
        {
            mounted = false;
            driver::setWearTracking(false);
            if (!driver::writeByte(kSignatureFirstAddress, kErasedByte))
                return false;
            u8 stack[kMaxGhostDirectories] = {'~'};
            if (!writeGhostStack(stack, 1))
                return false;
            for (u16 address = kMetadataBytes; address < kEepromSize; ++address)
            {
                if (!driver::writeByte(address, kErasedByte))
                    return false;
            }
            driver::resetWriteCount();
            if (!driver::writeByte(kSignatureSecondAddress, kSignatureSecond) || !driver::writeByte(kSignatureFirstAddress, kSignatureFirst))
                return false;
            driver::setWearTracking(true);
            if (scan())
                return true;
            mutationFailed();
            return false;
        }

        bool init()
        {
            mounted = false;
            driver::setWearTracking(false);
            u8 first = 0;
            u8 second = 0;
            if (!driver::readByte(kSignatureFirstAddress, &first) || !driver::readByte(kSignatureSecondAddress, &second))
                return false;
            if (first == kSignatureFirst && second == kSignatureSecond)
            {
                if (driver::loadWriteCount() && scan())
                    return true;
                driver::setWearTracking(false);
                return false;
            }
            if (first != kErasedByte)
                return false;
            for (u16 address = 1; address < kEepromSize; ++address)
            {
                u8 value = 0;
                if (!driver::readByte(address, &value) || value != kErasedByte)
                    return false;
            }
            return format();
        }

        Status validateFilePath(u8 parent, u8 name)
        {
            if (!mounted)
                return Status::IoError;
            if (!utility::isDirectoryChar(static_cast<char>(parent)) || !utility::isLowerLetter(static_cast<char>(name)))
                return Status::InvalidPath;
            if (!directoryExists(parent))
                return Status::DirectoryNotFound;
            return Status::Ok;
        }

        Status getFile(u8 parent, u8 name, FileEntry *entry)
        {
            Status status = validateFilePath(parent, name);
            if (status != Status::Ok)
                return status;
            return findFile(parent, name, entry) ? Status::Ok : Status::FileNotFound;
        }

        Status writeFile(u8 parent, u8 name, const u8 *data, u16 length)
        {
            Status status = validateFilePath(parent, name);
            if (status != Status::Ok)
                return status;
            if (length > kMaxFileBytes)
                return Status::BufferFull;
            if (!validPayload(data, length))
                return Status::InvalidByte;
            FileEntry existing;
            bool exists = findFile(parent, name, &existing);
            if (exists && kernel::binaryInUse(existing.startPage))
                return Status::FileBusy;
            u16 needed = pagesForLength(length);
            u16 startPage = 0;
            u16 allocationPages = needed;
            bool inPlace = false;
            if (exists && (needed <= existing.pages || isFreeRange(static_cast<u16>(existing.startPage + existing.pages), static_cast<u16>(needed - existing.pages))))
            {
                startPage = existing.startPage;
                allocationPages = needed > existing.pages ? needed : existing.pages;
                inPlace = true;
            }
            else if (!findAllocation(needed, &startPage))
            {
                return freePageCount() + (exists ? existing.pages : 0) >= needed ? Status::StorageFragmented : Status::StorageFull;
            }
            if (!writeRecord(startPage, allocationPages, parent, name, data, length))
                return mutationFailed();
            if (exists && !inPlace && !eraseRegion(existing.startPage, existing.pages))
                return mutationFailed();
            if (!removeGhostDirectory(parent))
                return mutationFailed();
            return finishMutation();
        }

        Status createFile(u8 parent, u8 name)
        {
            Status status = validateFilePath(parent, name);
            if (status != Status::Ok)
                return status;
            FileEntry existing;
            if (findFile(parent, name, &existing))
                return Status::FileExists;
            return writeFile(parent, name, nullptr, 0);
        }

        Status deleteFile(u8 parent, u8 name)
        {
            FileEntry entry;
            Status status = getFile(parent, name, &entry);
            if (status != Status::Ok)
                return status;
            if (kernel::binaryInUse(entry.startPage))
                return Status::FileBusy;
            if (!eraseRegion(entry.startPage, entry.pages))
                return mutationFailed();
            return finishMutation();
        }

        Status moveOrCopyFile(u8 oldParent, u8 oldName, u8 newParent, u8 newName, bool copy)
        {
            FileEntry source;
            Status status = getFile(oldParent, oldName, &source);
            if (status != Status::Ok)
                return status;
            status = validateFilePath(newParent, newName);
            if (status != Status::Ok)
                return status;
            if (oldParent == newParent && oldName == newName)
                return Status::SamePath;
            FileEntry target;
            if (findFile(newParent, newName, &target))
                return Status::FileExists;
            if (copy)
            {
                u16 length = 0;
                if (!readFile(source, workspace, kMaxFileBytes, &length))
                    return Status::IoError;
                return writeFile(newParent, newName, workspace, length);
            }
            if (kernel::binaryInUse(source.startPage))
                return Status::FileBusy;
            u16 address = static_cast<u16>(source.startPage * kPageSize);
            if (!driver::writeByte(address, newParent) || !driver::writeByte(address + 1, newName) || !removeGhostDirectory(newParent))
                return mutationFailed();
            return finishMutation();
        }

        Status makeDirectory(u8 directory)
        {
            if (!mounted)
                return Status::IoError;
            if (!utility::isUpperLetter(static_cast<char>(directory)))
                return Status::InvalidArgument;
            if (directoryExists(directory))
                return Status::DirectoryExists;
            u8 stack[kMaxGhostDirectories];
            u8 count = 0;
            if (!readGhostStack(stack, &count))
                return Status::IoError;
            if (count >= kMaxGhostDirectories)
                return Status::GhostFull;
            stack[count++] = directory;
            if (!writeGhostStack(stack, count))
                return mutationFailed();
            return finishMutation();
        }

        Status removeDirectory(u8 directory)
        {
            if (!mounted)
                return Status::IoError;
            if (directory == '/' || directory == '~')
                return Status::DirectoryProtected;
            if (!directoryExists(directory))
                return Status::DirectoryNotFound;
            if (fileMask(directory))
                return Status::DirectoryNotEmpty;
            if (!removeGhostDirectory(directory))
                return mutationFailed();
            return finishMutation();
        }

        Status renameDirectory(u8 oldName, u8 newName)
        {
            if (!mounted)
                return Status::IoError;
            if (!utility::isUpperLetter(static_cast<char>(oldName)) || !utility::isUpperLetter(static_cast<char>(newName)))
                return Status::InvalidPath;
            if (!directoryExists(oldName))
                return Status::DirectoryNotFound;
            if (oldName == newName)
                return Status::SamePath;
            if (directoryExists(newName))
                return Status::DirectoryExists;
            u16 cursor = kFirstDataPage;
            FileEntry entry;
            while (nextFile(cursor, &entry))
            {
                if (entry.parent == oldName && kernel::binaryInUse(entry.startPage))
                    return Status::FileBusy;
            }
            cursor = kFirstDataPage;
            while (nextFile(cursor, &entry))
            {
                if (entry.parent == oldName && !driver::writeByte(static_cast<u16>(entry.startPage * kPageSize), newName))
                    return mutationFailed();
            }
            u8 stack[kMaxGhostDirectories];
            u8 count = 0;
            if (!readGhostStack(stack, &count))
                return mutationFailed();
            for (u8 index = 0; index < count; ++index)
            {
                if (stack[index] == oldName)
                {
                    stack[index] = newName;
                    if (!writeGhostStack(stack, count))
                        return mutationFailed();
                    break;
                }
            }
            return finishMutation();
        }

    }

    namespace assembler
    {

        enum class OperandForm : u8
        {
            None,
            Register,
            Value,
            RegisterValue
        };

        enum InstructionFlag : u8
        {
            ImmediateAllowed = 1,
            Branch = 2,
            WritableFirst = 4
        };

        struct InstructionSpec
        {
            OperandForm form;
            u8 flags;
        };

        const InstructionSpec kInstructionSpecs[] PROGMEM = {
            {OperandForm::None, 0},
            {OperandForm::None, 0},
            {OperandForm::None, 0},
            {OperandForm::RegisterValue, ImmediateAllowed | Branch},
            {OperandForm::RegisterValue, ImmediateAllowed | Branch},
            {OperandForm::Value, ImmediateAllowed | Branch},
            {OperandForm::Value, ImmediateAllowed | Branch},
            {OperandForm::Value, ImmediateAllowed | Branch},
            {OperandForm::Value, ImmediateAllowed | Branch},
            {OperandForm::Value, ImmediateAllowed | Branch},
            {OperandForm::Value, ImmediateAllowed | Branch},
            {OperandForm::Value, ImmediateAllowed | Branch},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::Register, WritableFirst},
            {OperandForm::Register, WritableFirst},
            {OperandForm::Register, WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::Register, WritableFirst},
            {OperandForm::Value, ImmediateAllowed},
            {OperandForm::Value, ImmediateAllowed},
            {OperandForm::Value, ImmediateAllowed},
            {OperandForm::Register, WritableFirst},
            {OperandForm::Value, ImmediateAllowed},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed | WritableFirst},
            {OperandForm::RegisterValue, ImmediateAllowed}};

        InstructionSpec instructionSpec(Opcode opcode)
        {
            u8 index = static_cast<u8>(opcode);
            if (index >= static_cast<u8>(Opcode::Count))
                return {OperandForm::None, 0};
            return {
                static_cast<OperandForm>(pgm_read_byte(&kInstructionSpecs[index].form)),
                pgm_read_byte(&kInstructionSpecs[index].flags)};
        }

        Opcode findOpcode(const char *mnemonic)
        {
            for (u8 index = 0; index < static_cast<u8>(Opcode::Count); ++index)
            {
                if (utility::equalsFlash(mnemonic, strings::kOpcodeNames[index]))
                    return static_cast<Opcode>(index);
            }
            return Opcode::Count;
        }

        bool parseRegister(const char *text, u8 *value)
        {
            if (!text || !value || !text[0] || text[1])
                return false;
            for (u8 index = 0; index < kRegisterCount; ++index)
            {
                if (text[0] == static_cast<char>(pgm_read_byte(strings::kRegisterNames + index)))
                {
                    *value = index;
                    return true;
                }
            }
            return false;
        }

        struct Operand
        {
            u8 value = 0;
            bool isRegister = false;
            bool absolute = false;
        };

        bool parseValue(const char *text, bool branch, Operand *operand)
        {
            if (!text || !operand || !*text)
                return false;
            *operand = Operand{};
            if (parseRegister(text, &operand->value))
            {
                operand->isRegister = true;
                return true;
            }
            size_t length = strlen(text);
            if (text[0] == '[' || text[length - 1] == ']')
            {
                if (!branch || length < 3 || text[0] != '[' || text[length - 1] != ']' || length - 2 >= kTokenCapacity)
                    return false;
                char inner[kTokenCapacity];
                memcpy(inner, text + 1, length - 2);
                inner[length - 2] = 0;
                operand->absolute = true;
                if (parseRegister(inner, &operand->value))
                {
                    operand->isRegister = true;
                    return true;
                }
                u32 value = 0;
                if (!utility::parseUnsigned(inner, kMaxAbsoluteImmediate, &value))
                    return false;
                operand->value = static_cast<u8>(value);
                return true;
            }
            s32 value = 0;
            if (length == 3 && text[0] == '\'' && text[2] == '\'')
                value = static_cast<u8>(text[1]);
            else if (!utility::parseImmediate(text, &value))
                return false;
            if (value < kMinImmediate || value > kMaxImmediate)
                return false;
            operand->value = static_cast<u8>(value + kImmediateBias);
            return true;
        }

        enum class LineKind : u8
        {
            Ignored,
            Instruction,
            Invalid
        };

        struct TokenLine
        {
            char mnemonic[kTokenCapacity] = {};
            char first[kTokenCapacity] = {};
            char second[kTokenCapacity] = {};
            u8 count = 0;
        };

        char *stripListingPrefix(char *line)
        {
            char *cursor = utility::trim(line);
            if (!cursor || !*cursor)
                return cursor;
            char *probe = cursor;
            if (*probe == '#')
                ++probe;
            char *digits = probe;
            while (*probe >= '0' && *probe <= '9')
                ++probe;
            if (probe == digits)
                return cursor;
            while (utility::isSpace(*probe))
                ++probe;
            return *probe == '|' ? utility::trim(probe + 1) : cursor;
        }

        LineKind tokenizeLine(char *line, TokenLine *tokens)
        {
            if (!line || !tokens)
                return LineKind::Invalid;
            char *cursor = stripListingPrefix(line);
            if (!cursor || !*cursor || *cursor == ';' || *cursor == '#')
                return LineKind::Ignored;
            *tokens = TokenLine{};
            char *destinations[] = {tokens->mnemonic, tokens->first, tokens->second};
            u8 tokenCount = 0;
            while (*cursor)
            {
                while (utility::isSpace(*cursor))
                    ++cursor;
                if (!*cursor || *cursor == ';' || *cursor == '|')
                    break;
                if (tokenCount >= sizeof(destinations) / sizeof(destinations[0]))
                    return LineKind::Invalid;
                char *token = destinations[tokenCount];
                u8 length = 0;
                if (*cursor == '\'')
                {
                    token[length++] = *cursor++;
                    if (!*cursor)
                        return LineKind::Invalid;
                    token[length++] = *cursor++;
                    if (*cursor != '\'')
                        return LineKind::Invalid;
                    token[length++] = *cursor++;
                    if (*cursor && !utility::isSpace(*cursor) && *cursor != ';' && *cursor != '|')
                        return LineKind::Invalid;
                }
                else
                {
                    while (*cursor && !utility::isSpace(*cursor) && *cursor != ';' && *cursor != '|')
                    {
                        if (length + 1 >= kTokenCapacity)
                            return LineKind::Invalid;
                        token[length++] = *cursor++;
                    }
                }
                token[length] = 0;
                ++tokenCount;
            }
            if (!tokenCount)
                return LineKind::Invalid;
            tokens->count = static_cast<u8>(tokenCount - 1);
            return LineKind::Instruction;
        }

        u8 operandCount(OperandForm form)
        {
            if (form == OperandForm::None)
                return 0;
            return form == OperandForm::RegisterValue ? 2 : 1;
        }

        Status emitInstruction(const TokenLine &tokens, u8 *output)
        {
            if (!output)
                return Status::IoError;
            Opcode opcode = findOpcode(tokens.mnemonic);
            if (opcode == Opcode::Count)
                return Status::UnknownOpcode;
            InstructionSpec spec = instructionSpec(opcode);
            if (tokens.count != operandCount(spec.form))
                return Status::OperandCount;
            u8 first = 0;
            u8 second = 0;
            Operand value;
            bool hasValue = spec.form == OperandForm::Value || spec.form == OperandForm::RegisterValue;
            if (spec.form == OperandForm::Register || spec.form == OperandForm::RegisterValue)
            {
                if (!parseRegister(tokens.first, &first))
                    return Status::InvalidOperand;
                if ((spec.flags & WritableFirst) && first == kZeroRegister)
                    return Status::InvalidOperand;
            }
            if (hasValue)
            {
                const char *text = spec.form == OperandForm::Value ? tokens.first : tokens.second;
                if (!parseValue(text, (spec.flags & Branch) != 0, &value))
                    return Status::InvalidOperand;
                if (!value.isRegister && !(spec.flags & ImmediateAllowed))
                    return Status::InvalidOperand;
                if (spec.form == OperandForm::Value)
                    first = value.value;
                else
                    second = value.value;
            }
            u8 encoded = static_cast<u8>(opcode);
            if (hasValue)
            {
                if (value.absolute)
                    encoded = static_cast<u8>(encoded + (value.isRegister ? kAbsoluteRegisterOpcodeBias : kAbsoluteImmediateOpcodeBias));
                else if (!value.isRegister)
                    encoded = static_cast<u8>(encoded + kRelativeImmediateOpcodeBias);
            }
            output[0] = encoded;
            output[1] = first;
            output[2] = second;
            return Status::Ok;
        }

        Status assemble(const u8 *source, u16 sourceLength, u8 *output, u16 capacity, u16 *outputLength, u16 *errorLine)
        {
            if (!source || !output || !outputLength || !errorLine)
                return Status::IoError;
            *outputLength = 0;
            *errorLine = 0;
            if (sourceLength > kMaxFileBytes || capacity > kMaxFileBytes)
                return Status::BufferFull;
            char line[kSourceLineCapacity];
            u16 lineLength = 0;
            u16 outputPosition = 0;
            u16 currentLine = 0;
            for (u16 index = 0; index <= sourceLength; ++index)
            {
                u8 value = index == sourceLength ? static_cast<u8>('\n') : source[index];
                if (value == '\r')
                    continue;
                if (value != '\n')
                {
                    if (!utility::isTextByte(value))
                    {
                        *errorLine = currentLine;
                        return Status::InvalidByte;
                    }
                    if (static_cast<size_t>(lineLength) + 1 >= sizeof(line))
                    {
                        *errorLine = currentLine;
                        return Status::BufferFull;
                    }
                    line[lineLength++] = static_cast<char>(value);
                    continue;
                }
                line[lineLength] = 0;
                TokenLine tokens;
                LineKind kind = tokenizeLine(line, &tokens);
                if (kind == LineKind::Invalid)
                {
                    *errorLine = currentLine;
                    return Status::AssemblySyntax;
                }
                if (kind == LineKind::Instruction)
                {
                    if (static_cast<u32>(outputPosition) + kInstructionBytes > capacity)
                    {
                        *errorLine = currentLine;
                        return Status::BufferFull;
                    }
                    Status status = emitInstruction(tokens, output + outputPosition);
                    if (status != Status::Ok)
                    {
                        *errorLine = currentLine;
                        return status;
                    }
                    outputPosition = static_cast<u16>(outputPosition + kInstructionBytes);
                }
                lineLength = 0;
                ++currentLine;
            }
            if (!outputPosition)
                return Status::EmptySource;
            *outputLength = outputPosition;
            return Status::Ok;
        }

        struct DecodedInstruction
        {
            Opcode opcode = Opcode::Count;
            InstructionSpec spec = {OperandForm::None, 0};
            u8 first = 0;
            u8 second = 0;
            bool immediate = false;
            bool absolute = false;
        };

        VmExit decodeInstruction(const u8 *bytes, DecodedInstruction *instruction)
        {
            if (!bytes || !instruction)
                return VmExit::MalformedEncoding;
            *instruction = DecodedInstruction{};
            u8 encoded = bytes[0];
            u8 base = encoded;
            if (encoded >= kAbsoluteImmediateOpcodeBias)
            {
                base = static_cast<u8>(encoded - kAbsoluteImmediateOpcodeBias);
                instruction->absolute = true;
                instruction->immediate = true;
            }
            else if (encoded >= kAbsoluteRegisterOpcodeBias)
            {
                base = static_cast<u8>(encoded - kAbsoluteRegisterOpcodeBias);
                instruction->absolute = true;
            }
            else if (encoded >= kRelativeImmediateOpcodeBias)
            {
                base = static_cast<u8>(encoded - kRelativeImmediateOpcodeBias);
                instruction->immediate = true;
            }
            if (base >= static_cast<u8>(Opcode::Count))
                return VmExit::InvalidOpcode;
            instruction->opcode = static_cast<Opcode>(base);
            instruction->spec = instructionSpec(instruction->opcode);
            InstructionSpec spec = instruction->spec;
            if ((instruction->absolute && !(spec.flags & Branch)) || (instruction->immediate && !(spec.flags & ImmediateAllowed)))
                return VmExit::InvalidOpcode;
            instruction->first = bytes[1];
            instruction->second = bytes[2];
            if (spec.form == OperandForm::None)
            {
                return (bytes[1] || bytes[2]) ? VmExit::MalformedEncoding : VmExit::Success;
            }
            if (spec.form != OperandForm::RegisterValue && bytes[2])
                return VmExit::MalformedEncoding;
            if (spec.form == OperandForm::Register || spec.form == OperandForm::RegisterValue)
            {
                if (bytes[1] >= kRegisterCount || ((spec.flags & WritableFirst) && bytes[1] == kZeroRegister))
                    return VmExit::InvalidRegister;
            }
            if (spec.form == OperandForm::Value || spec.form == OperandForm::RegisterValue)
            {
                u8 value = spec.form == OperandForm::Value ? bytes[1] : bytes[2];
                if (instruction->immediate)
                {
                    if (value == kErasedByte)
                        return VmExit::ReservedImmediate;
                }
                else if (value >= kRegisterCount)
                    return VmExit::InvalidRegister;
            }
            return VmExit::Success;
        }

    }

    namespace kernel
    {

        enum class ProcessState : u8
        {
            Unallocated,
            Runnable,
            Stopped,
            Dead
        };
        enum class Signal : u8
        {
            None = 0,
            Kill = 9,
            Term = 15,
            Cont = 18,
            Stop = 19
        };

        struct Registers
        {
            u16 values[kWritableRegisters] = {};
        };

        struct Process
        {
            u32 totalTickCount = 0;
            u16 binaryPage = 0;
            u16 binaryLength = 0;
            u16 programCounter = 0;
            u16 processId = 0;
            Registers registers;
            ProcessState state = ProcessState::Unallocated;
            Signal signal = Signal::None;
            s16 lastResult = 0;
            VmExit exitCode = VmExit::Success;
        };

        struct Context
        {
            u32 globalTickCount = 0;
            u16 nextProcessId = 1;
            u8 currentSlot = kProcessCount - 1;
            u16 outputPid = 0;
        };

        Process processTable[kProcessCount];
        Context context;

        void init()
        {
            for (u8 index = 0; index < kProcessCount; ++index)
                processTable[index] = Process{};
            context = Context{};
        }

        bool binaryInUse(u16 page)
        {
            for (u8 index = 0; index < kProcessCount; ++index)
            {
                const Process &process = processTable[index];
                if ((process.state == ProcessState::Runnable || process.state == ProcessState::Stopped) && process.binaryPage == page)
                    return true;
            }
            return false;
        }

        Process *findProcess(u16 processId)
        {
            if (!processId)
                return nullptr;
            for (u8 index = 0; index < kProcessCount; ++index)
            {
                Process &process = processTable[index];
                if (process.state != ProcessState::Unallocated && process.processId == processId)
                    return &process;
            }
            return nullptr;
        }

        u16 nextProcessId()
        {
            while (findProcess(context.nextProcessId))
            {
                if (++context.nextProcessId == 0)
                    context.nextProcessId = 1;
            }
            u16 result = context.nextProcessId;
            if (++context.nextProcessId == 0)
                context.nextProcessId = 1;
            return result;
        }

        Status startProcess(const storage::FileEntry &file, u16 *processId)
        {
            if (!processId || !file.length || file.length > kMaxFileBytes || file.length % kInstructionBytes || file.startPage < kFirstDataPage || static_cast<u32>(file.startPage) + file.pages > kReservedPage || file.pages != storage::pagesForLength(file.length))
                return Status::InvalidBinary;
            for (u8 index = 0; index < kProcessCount; ++index)
            {
                if (processTable[index].state != ProcessState::Unallocated && processTable[index].state != ProcessState::Dead)
                    continue;
                Process process;
                process.binaryPage = file.startPage;
                process.binaryLength = file.length;
                process.processId = nextProcessId();
                process.state = ProcessState::Runnable;
                processTable[index] = process;
                *processId = process.processId;
                return Status::Ok;
            }
            return Status::ProcessTableFull;
        }

        u16 registerValue(const Process &process, u8 index)
        {
            return index < kWritableRegisters ? process.registers.values[index] : 0;
        }

        void writeResult(Process &process, u8 index, s32 result)
        {
            u16 word = static_cast<u16>(result);
            if (index < kWritableRegisters)
                process.registers.values[index] = word;
            process.lastResult = static_cast<s16>(utility::signedWord(word));
        }

        void closeOutput()
        {
            if (!context.outputPid)
                return;
            io::newline();
            context.outputPid = 0;
        }

        void writeOutput(u16 pid, u8 value)
        {
            if (context.outputPid != pid)
            {
                closeOutput();
                io::printUnsigned(pid);
                io::printFlash(strings::kOutputPrompt);
                context.outputPid = pid;
            }
            if (value == '\n')
            {
                closeOutput();
            }
            else if (value >= kPrintableMin && value <= kPrintableMax && value != '\\')
            {
                io::printChar(static_cast<char>(value));
            }
            else
            {
                io::printFlash(strings::kHexEscape);
                io::printHex(value, 2);
            }
        }

        int hexDigit(char value)
        {
            if (value >= '0' && value <= '9')
                return value - '0';
            if (value >= 'A' && value <= 'F')
                return value - 'A' + 10;
            if (value >= 'a' && value <= 'f')
                return value - 'a' + 10;
            return -1;
        }

        bool readInput(u16 pid, u8 &result)
        {
            closeOutput();
            char line[kProcessInputCapacity];
            for (;;)
            {
                io::printUnsigned(pid);
                io::printFlash(strings::kInputPrompt);
                io::flush();
                u16 length = 0;
                Status status = io::readLine(line, sizeof(line), &length, InputMode::Process);
                if (status != Status::Ok)
                {
                    io::emitStatus(status);
                    continue;
                }
                if (length == 2 && line[0] == '^' && line[1] == 'x')
                    return false;
                if (!length || length == 1)
                {
                    result = length ? static_cast<u8>(line[0]) : 0;
                    return true;
                }
                if (length == 4 && line[0] == '\\' && line[1] == 'x')
                {
                    int high = hexDigit(line[2]);
                    int low = hexDigit(line[3]);
                    if (high >= 0 && low >= 0)
                    {
                        result = static_cast<u8>((high << 4) | low);
                        return true;
                    }
                }
                io::emitStatus(Status::InvalidArgument);
            }
        }

        bool terminate(Process &process, VmExit status)
        {
            closeOutput();
            process.state = ProcessState::Dead;
            process.exitCode = status;
            process.signal = Signal::None;
            if (process.processId)
            {
                io::printChar('#');
                io::printUnsigned(process.processId);
                io::printFlash(strings::kColumnSeparator);
                io::printSigned(static_cast<s16>(status));
                io::newline();
            }
            return false;
        }

        void tick(Process &process)
        {
            if (process.totalTickCount >= kCounterPanicLimit - 1UL)
                system::kernelPanic(Status::TickExhausted);
            ++process.totalTickCount;
        }

        bool branchTarget(u16 current, s32 operand, u16 instructionCount, bool absolute, u16 *target)
        {
            if (!target)
                return false;
            s32 destination = absolute ? operand : static_cast<s32>(current) + operand;
            if (destination < 0 || destination >= instructionCount)
                return false;
            *target = static_cast<u16>(destination);
            return true;
        }

        bool branchCondition(Opcode opcode, u16 first, s16 result)
        {
            switch (opcode)
            {
            case Opcode::IfNonzero:
                return first != 0;
            case Opcode::ZeroEqual:
                return first == 0;
            case Opcode::Equal:
                return result == 0;
            case Opcode::BiggerEqual:
                return result >= 0;
            case Opcode::SmallerEqual:
                return result <= 0;
            case Opcode::BiggerThan:
                return result > 0;
            case Opcode::SmallerThan:
                return result < 0;
            case Opcode::NotEqual:
                return result != 0;
            case Opcode::Jump:
                return true;
            default:
                return false;
            }
        }

        VmExit arithmetic(Opcode opcode, u16 first, u16 second, s32 signedSecond, s32 *result)
        {
            if (!result)
                return VmExit::MalformedEncoding;
            s32 signedFirst = utility::signedWord(first);
            switch (opcode)
            {
            case Opcode::Add:
                *result = signedFirst + signedSecond;
                break;
            case Opcode::Subtract:
                *result = signedFirst - signedSecond;
                break;
            case Opcode::Multiply:
                *result = signedFirst * signedSecond;
                break;
            case Opcode::Divide:
                if (!signedSecond)
                    return VmExit::DivisionByZero;
                *result = signedFirst / signedSecond;
                break;
            case Opcode::Modulo:
                if (!signedSecond)
                    return VmExit::ModuloByZero;
                *result = signedFirst % signedSecond;
                break;
            case Opcode::And:
                *result = static_cast<u16>(first & second);
                break;
            case Opcode::Or:
                *result = static_cast<u16>(first | second);
                break;
            case Opcode::Xor:
                *result = static_cast<u16>(first ^ second);
                break;
            case Opcode::Not:
                *result = static_cast<u16>(~second);
                break;
            default:
                return VmExit::InvalidOpcode;
            }
            return VmExit::Success;
        }

        bool step(Process &process)
        {
            if (process.state != ProcessState::Runnable)
                return false;
            if (!process.binaryLength || process.binaryLength % kInstructionBytes || process.binaryLength > kMaxFileBytes)
                return terminate(process, VmExit::FetchFailure);
            u16 instructionCount = static_cast<u16>(process.binaryLength / kInstructionBytes);
            u16 current = process.programCounter;
            if (current >= instructionCount)
                return terminate(process, current == instructionCount ? VmExit::Success : VmExit::InvalidBranch);
            u16 offset = static_cast<u16>(current * kInstructionBytes);
            u8 bytes[kInstructionBytes];
            for (u8 index = 0; index < kInstructionBytes; ++index)
            {
                if (!storage::readProgramByte(process.binaryPage, static_cast<u16>(offset + index), bytes + index))
                    return terminate(process, VmExit::FetchFailure);
            }
            assembler::DecodedInstruction instruction;
            VmExit status = assembler::decodeInstruction(bytes, &instruction);
            if (status != VmExit::Success)
                return terminate(process, status);
            u16 first = 0;
            u16 second = 0;
            s32 signedSecond = 0;
            assembler::OperandForm form = instruction.spec.form;
            if (form == assembler::OperandForm::Register || form == assembler::OperandForm::RegisterValue)
                first = registerValue(process, instruction.first);
            if (form == assembler::OperandForm::Value || form == assembler::OperandForm::RegisterValue)
            {
                u8 operand = form == assembler::OperandForm::Value ? instruction.first : instruction.second;
                if (instruction.immediate)
                {
                    signedSecond = instruction.absolute ? static_cast<s32>(operand) : static_cast<s32>(operand) - kImmediateBias;
                    second = static_cast<u16>(signedSecond);
                }
                else
                {
                    second = registerValue(process, operand);
                    signedSecond = utility::signedWord(second);
                }
            }
            u16 next = static_cast<u16>(current + 1);
            Opcode opcode = instruction.opcode;
            if (instruction.spec.flags & assembler::Branch)
            {
                if (branchCondition(opcode, first, process.lastResult) && !branchTarget(current, signedSecond, instructionCount, instruction.absolute, &next))
                    return terminate(process, VmExit::InvalidBranch);
            }
            else
            {
                switch (opcode)
                {
                case Opcode::ExitSuccess:
                case Opcode::ExitFailure:
                    process.programCounter = next;
                    tick(process);
                    return terminate(process, opcode == Opcode::ExitSuccess ? VmExit::Success : VmExit::ExplicitFailure);
                case Opcode::Nop:
                    break;
                case Opcode::Add:
                case Opcode::Subtract:
                case Opcode::Multiply:
                case Opcode::Divide:
                case Opcode::Modulo:
                case Opcode::And:
                case Opcode::Or:
                case Opcode::Xor:
                case Opcode::Not:
                {
                    s32 result = 0;
                    status = arithmetic(opcode, first, second, signedSecond, &result);
                    if (status != VmExit::Success)
                        return terminate(process, status);
                    writeResult(process, instruction.first, result);
                    break;
                }
                case Opcode::Increment:
                    writeResult(process, instruction.first, static_cast<s32>(first) + 1);
                    break;
                case Opcode::Decrement:
                    writeResult(process, instruction.first, static_cast<s32>(first) - 1);
                    break;
                case Opcode::Zero:
                    writeResult(process, instruction.first, 0);
                    break;
                case Opcode::Copy:
                    writeResult(process, instruction.first, second);
                    break;
                case Opcode::Input:
                case Opcode::Receive:
                {
                    u8 value = 0;
                    if (!readInput(process.processId, value))
                        return terminate(process, VmExit::InputCancelled);
                    writeResult(process, instruction.first, value);
                    break;
                }
                case Opcode::Output:
                case Opcode::Transmit:
                    writeOutput(process.processId, static_cast<u8>(second));
                    break;
                case Opcode::High:
                case Opcode::Low:
                    if (!driver::isDigitalPin(second))
                        return terminate(process, VmExit::InvalidPin);
                    driver::writeDigital(static_cast<u8>(second), opcode == Opcode::High);
                    break;
                case Opcode::DigitalInput:
                    if (!driver::isDigitalPin(second))
                        return terminate(process, VmExit::InvalidPin);
                    writeResult(process, instruction.first, driver::readDigital(static_cast<u8>(second)));
                    break;
                case Opcode::AnalogInput:
                    if (!driver::isAnalogPin(second))
                        return terminate(process, VmExit::InvalidPin);
                    writeResult(process, instruction.first, driver::readAnalog(static_cast<u8>(second)));
                    break;
                case Opcode::Pwm:
                    if (!driver::isPwmPin(first))
                        return terminate(process, VmExit::InvalidPin);
                    if (second > kPwmMax)
                        return terminate(process, VmExit::InvalidPwmDuty);
                    driver::writePwm(static_cast<u8>(first), static_cast<u8>(second));
                    break;
                default:
                    return terminate(process, VmExit::InvalidOpcode);
                }
            }
            process.programCounter = next;
            tick(process);
            if (next == instructionCount)
                return terminate(process, VmExit::Success);
            return true;
        }

        void applySignal(Process &process)
        {
            Signal signal = process.signal;
            process.signal = Signal::None;
            switch (signal)
            {
            case Signal::None:
                break;
            case Signal::Cont:
                if (process.state == ProcessState::Stopped)
                    process.state = ProcessState::Runnable;
                break;
            case Signal::Stop:
                if (process.state == ProcessState::Runnable)
                    process.state = ProcessState::Stopped;
                break;
            case Signal::Term:
                terminate(process, VmExit::Terminated);
                break;
            case Signal::Kill:
                terminate(process, VmExit::Killed);
                break;
            }
        }

        bool validSignal(Signal signal)
        {
            return signal == Signal::Kill || signal == Signal::Term || signal == Signal::Cont || signal == Signal::Stop;
        }

        Status setSignal(u16 processId, Signal signal)
        {
            if (!validSignal(signal))
                return Status::InvalidSignal;
            Process *process = findProcess(processId);
            if (!process)
                return Status::ProcessNotFound;
            if (process->state == ProcessState::Dead)
                return Status::ProcessDead;
            if (process->signal == Signal::Kill || (process->signal == Signal::Term && signal != Signal::Kill))
                return Status::Ok;
            process->signal = signal;
            return Status::Ok;
        }

        void beginSchedulingPass()
        {
            if (context.globalTickCount >= kCounterPanicLimit - 1UL)
                system::kernelPanic(Status::TickExhausted);
            ++context.globalTickCount;
            for (u8 index = 0; index < kProcessCount; ++index)
            {
                Process &process = processTable[index];
                if (process.state == ProcessState::Runnable || process.state == ProcessState::Stopped)
                    applySignal(process);
            }
        }

        int schedule()
        {
            beginSchedulingPass();
            for (u8 count = 0; count < kProcessCount; ++count)
            {
                u8 candidate = static_cast<u8>((context.currentSlot + count + 1) % kProcessCount);
                if (processTable[candidate].state != ProcessState::Runnable)
                    continue;
                context.currentSlot = candidate;
                return candidate;
            }
            return -1;
        }

        void runSlice(Process &process, bool unlimited)
        {
            u8 remaining = kTimeQuantum;
            while (process.state == ProcessState::Runnable && (unlimited || remaining))
            {
                system::updateClock();
                if (!step(process))
                    break;
                if (!unlimited)
                    --remaining;
            }
            closeOutput();
        }

        bool runQuantum()
        {
            int selected = schedule();
            if (selected < 0)
                return false;
            runSlice(processTable[selected], false);
            return true;
        }

        void runLaunched(u16 pid, bool unlimited)
        {
            beginSchedulingPass();
            Process *process = findProcess(pid);
            if (!process)
                return;
            context.currentSlot = static_cast<u8>(process - processTable);
            runSlice(*process, unlimited);
        }

    }

    namespace system
    {

        struct CommandSpec
        {
            u8 minArgs;
            u8 maxArgs;
            u8 safe;
        };

        const CommandSpec kCommandSpecs[] PROGMEM = {
            {0, 1, 1},
            {0, 0, 1},
            {0, 0, 0},
            {0, 0, 0},
            {0, 0, 0},
            {0, 1, 0},
            {0, 1, 0},
            {1, 1, 0},
            {1, 1, 0},
            {1, 2, 0},
            {1, 1, 0},
            {1, 1, 0},
            {2, 2, 0},
            {2, 2, 0},
            {1, 1, 0},
            {0, 1, 0},
            {0, 0, 1},
            {0, 0, 1},
            {0, 0, 1},
            {2, 2, 0},
            {1, 1, 0},
            {1, 1, 0},
            {0, 0, 0},
            {1, 1, 0},
            {1, 1, 0},
            {1, 1, 0},
            {2, 2, 0},
            {0, 0, 1},
            {0, 0, 1}};

        static_assert(sizeof(kCommandSpecs) / sizeof(kCommandSpecs[0]) == static_cast<u8>(Command::Count), "command specs");

        struct CommandLine
        {
            Command command = Command::Empty;
            char *argOne = nullptr;
            char *argTwo = nullptr;
            char *rest = nullptr;
            u8 argCount = 0;
        };

        struct FilePath
        {
            u8 parent = 0;
            u8 name = 0;
        };

        struct EditorState
        {
            u16 length = 0;
            u16 historyLength = 0;
            u16 insertedBreak = kNoOffset;
        };

        u8 workingDirectory = '~';
        bool safeMode = false;
        bool running = true;
        bool rebootRequested = false;
        u32 uptimeValue = 0;
        u32 lastClockValue = 0;
        bool clockStarted = false;

        [[noreturn]] void kernelPanic(Status status)
        {
            kernel::closeOutput();
            io::emitStatus(status);
            io::printFlashLine(strings::kPanicSeparator);
            io::flush();
            driver::halt();
        }

        void clockInit()
        {
            uptimeValue = 0;
            lastClockValue = driver::millis();
            clockStarted = true;
        }

        void updateClock()
        {
            if (!clockStarted)
                clockInit();
            u32 current = driver::millis();
            if (current < lastClockValue || current >= kCounterPanicLimit)
                kernelPanic(Status::TimeExhausted);
            u32 elapsed = current - lastClockValue;
            lastClockValue = current;
            if (elapsed >= kCounterPanicLimit || uptimeValue >= kCounterPanicLimit - elapsed)
                kernelPanic(Status::TimeExhausted);
            uptimeValue += elapsed;
        }

        CommandSpec commandSpec(Command command)
        {
            u8 index = static_cast<u8>(command);
            if (index >= static_cast<u8>(Command::Count))
                return {0, 0, 0};
            return {
                pgm_read_byte(&kCommandSpecs[index].minArgs),
                pgm_read_byte(&kCommandSpecs[index].maxArgs),
                pgm_read_byte(&kCommandSpecs[index].safe)};
        }

        Command findCommand(const char *name)
        {
            if (!name || !*name)
                return Command::Empty;
            if (!name[1] || name[2])
                return Command::Unknown;
            for (u8 index = 0; index < static_cast<u8>(Command::Count); ++index)
            {
                if (utility::equalsFlash(name, strings::kCommandNames[index]))
                    return static_cast<Command>(index);
            }
            return Command::Unknown;
        }

        CommandLine parseCommand(char *input)
        {
            CommandLine result;
            char *cursor = utility::trim(input);
            char *name = utility::takeToken(cursor);
            result.command = findCommand(name);
            if (result.command == Command::Empty || result.command == Command::Unknown || !cursor || !*cursor)
                return result;
            if (result.command == Command::Echo)
            {
                result.rest = cursor;
                result.argCount = 1;
                return result;
            }
            result.argOne = utility::takeToken(cursor);
            if (!result.argOne)
                return result;
            result.argCount = 1;
            if (!*cursor)
                return result;
            if (result.command == Command::Edit)
            {
                result.rest = cursor;
                result.argCount = 2;
                return result;
            }
            result.argTwo = utility::takeToken(cursor);
            if (result.argTwo)
                result.argCount = 2;
            if (*cursor)
                result.argCount = 3;
            return result;
        }

        bool parseFilePath(const char *path, u8 current, FilePath *result)
        {
            if (!path || !result)
                return false;
            size_t length = strlen(path);
            if (length == 1 && utility::isLowerLetter(path[0]) && current != '/')
            {
                result->parent = current;
                result->name = static_cast<u8>(path[0]);
                return true;
            }
            if (length == 3 && utility::isDirectoryChar(path[0]) && path[1] == '/' && utility::isLowerLetter(path[2]))
            {
                result->parent = static_cast<u8>(path[0]);
                result->name = static_cast<u8>(path[2]);
                return true;
            }
            if (length == 4 && path[0] == '/' && utility::isUpperLetter(path[1]) && path[2] == '/' && utility::isLowerLetter(path[3]))
            {
                result->parent = static_cast<u8>(path[1]);
                result->name = static_cast<u8>(path[3]);
                return true;
            }
            return false;
        }

        bool parseDirectoryPath(const char *path, u8 current, u8 *directory)
        {
            if (!path || !directory)
                return false;
            size_t length = strlen(path);
            if (length == 1)
            {
                if (path[0] == '.')
                    *directory = current;
                else if (path[0] == '/' || utility::isDirectoryChar(path[0]))
                    *directory = static_cast<u8>(path[0]);
                else
                    return false;
                return true;
            }
            if (length == 2 && path[0] == '.' && path[1] == '.')
            {
                *directory = '/';
                return true;
            }
            if (length == 2 && path[0] == '/' && utility::isUpperLetter(path[1]))
            {
                *directory = static_cast<u8>(path[1]);
                return true;
            }
            return false;
        }

        bool directoryExists(u8 directory)
        {
            return directory == '/' || storage::directoryExists(directory);
        }

        Status resolveFilePath(const char *text, FilePath *path)
        {
            if (!parseFilePath(text, workingDirectory, path))
                return Status::InvalidPath;
            return storage::validateFilePath(path->parent, path->name);
        }

        Status getFile(const char *text, storage::FileEntry *entry)
        {
            FilePath path;
            Status status = resolveFilePath(text, &path);
            if (status != Status::Ok)
                return status;
            return storage::findFile(path.parent, path.name, entry) ? Status::Ok : Status::FileNotFound;
        }

        void emitResult(Status status, char operation, u8 name)
        {
            if (status == Status::Ok)
                io::emitName(operation, name);
            else
                io::emitStatus(status);
        }

        void printEditorControls()
        {
            for (u8 index = 0; index < static_cast<u8>(EditorControl::Count); ++index)
            {
                io::printChar('[');
                io::printChar('^');
                io::printChar(static_cast<char>(pgm_read_byte(strings::kEditorKeys + index)));
                io::printChar(']');
            }
            io::newline();
        }

        void printHelp(const char *requested)
        {
            Command target = requested ? findCommand(requested) : Command::Empty;
            if (target == Command::Unknown)
            {
                io::emitStatus(Status::UnknownCommand);
                return;
            }
            if (safeMode && target != Command::Empty && !commandSpec(target).safe)
            {
                io::emitStatus(Status::SafeMode);
                return;
            }
            io::separator();
            u8 number = 0;
            for (u8 index = 0; index < static_cast<u8>(Command::Count); ++index)
            {
                Command command = static_cast<Command>(index);
                CommandSpec spec = commandSpec(command);
                if (safeMode && !spec.safe)
                    continue;
                ++number;
                if (target != Command::Empty && target != command)
                    continue;
                io::numberedPrefix(number);
                io::printFlashLine(strings::kCommandNames[index]);
            }
            io::separator();
        }

        void listDirectory(u8 directory)
        {
            if (directory == '/')
            {
                u32 mask = storage::directoryMask();
                io::printChar('~');
                for (u8 index = 0; index < kFileNamesPerDirectory; ++index)
                {
                    if (!(mask & (1UL << index)))
                        continue;
                    io::printChar(' ');
                    io::printChar(static_cast<char>('A' + index));
                }
                io::newline();
                return;
            }
            u32 mask = storage::fileMask(directory);
            if (!mask)
            {
                io::emitStatus(Status::Empty);
                return;
            }
            bool first = true;
            for (u8 index = 0; index < kFileNamesPerDirectory; ++index)
            {
                if (!(mask & (1UL << index)))
                    continue;
                if (!first)
                    io::printChar(' ');
                io::printChar(static_cast<char>('a' + index));
                first = false;
            }
            io::newline();
        }

        void printMetric(PGM_P label, u32 value)
        {
            io::printFlash(label);
            io::printFlash(strings::kColumnSeparator);
            io::printUnsigned(value);
            io::newline();
        }

        void showStorage()
        {
            io::separator();
            if (!storage::mounted)
            {
                printMetric(strings::kStorageSize, kEepromSize);
                io::printFlash(strings::kStorageSignature);
                io::printFlash(strings::kColumnSeparator);
                u8 first = 0;
                u8 second = 0;
                driver::readByte(kSignatureFirstAddress, &first);
                driver::readByte(kSignatureSecondAddress, &second);
                io::printHex(first, 2);
                io::printChar(' ');
                io::printHex(second, 2);
                io::newline();
            }
            else
            {
                printMetric(strings::kFileCount, storage::fileCount);
                printMetric(strings::kDirectoryCountLabel, utility::countBits(storage::directoryMask()));
                printMetric(strings::kLivePages, storage::livePageCount);
                printMetric(strings::kLargestExtent, storage::largestFreeRun());
                printMetric(strings::kFreePages, storage::freePageCount());
                u16 cursor = kFirstDataPage;
                storage::FileEntry entry;
                while (storage::nextFile(cursor, &entry))
                {
                    io::printChar('(');
                    io::printChar(static_cast<char>(entry.parent));
                    io::printChar('/');
                    io::printChar(static_cast<char>(entry.name));
                    io::printChar(')');
                    io::printFlash(strings::kColumnSeparator);
                    io::printUnsigned(entry.startPage);
                    io::newline();
                }
            }
            io::separator();
        }

        void dumpHex(const storage::FileEntry *entry, u16 length)
        {
            io::separator();
            for (u16 address = 0; address < length; address += kDumpRowBytes)
            {
                io::printHex(address, 4);
                io::printFlash(strings::kOutputPrompt);
                for (u8 index = 0; index < kDumpRowBytes && address + index < length; ++index)
                {
                    if (index)
                    {
                        if (index % kPageSize == 0)
                            io::printFlash(strings::kColumnSeparator);
                        else
                            io::printChar(' ');
                    }
                    u8 value = 0;
                    u16 offset = static_cast<u16>(address + index);
                    bool ok = entry ? storage::readFileByte(*entry, offset, &value) : driver::readByte(offset, &value);
                    if (!ok)
                    {
                        io::newline();
                        io::emitStatus(Status::IoError);
                        io::separator();
                        return;
                    }
                    io::printHex(value, 2);
                }
                io::newline();
            }
            io::separator();
        }

        u16 lineCount(const u8 *data, u16 length)
        {
            u16 count = 0;
            for (u16 index = 0; index < length; ++index)
            {
                if (data[index] == '\n')
                    ++count;
            }
            if (length && data[length - 1] != '\n')
                ++count;
            return count;
        }

        void printEditorLines(const u8 *data, u16 length, u16 number = 0)
        {
            bool atStart = true;
            for (u16 index = 0; index < length; ++index)
            {
                if (atStart)
                    io::numberedPrefix(number++);
                io::printChar(static_cast<char>(data[index]));
                atStart = data[index] == '\n';
            }
            if (length && !atStart)
                io::newline();
        }

        bool undoLine(EditorState &state)
        {
            if (!state.length)
                return false;
            u16 length = state.length;
            if (workspace[length - 1] == '\n')
                --length;
            while (length && workspace[length - 1] != '\n')
                --length;
            if (state.insertedBreak != kNoOffset && length == state.insertedBreak + 1)
                length = state.insertedBreak;
            state.length = length;
            return true;
        }

        bool redoLine(EditorState &state, u16 *start)
        {
            if (!start || state.length >= state.historyLength)
                return false;
            *start = state.length;
            if (state.insertedBreak == state.length && workspace[state.length] == '\n')
            {
                ++state.length;
                *start = state.length;
            }
            while (state.length < state.historyLength && workspace[state.length++] != '\n')
            {
            }
            if (state.insertedBreak != kNoOffset && *start < state.insertedBreak && state.length == state.insertedBreak + 1)
                state.length = state.insertedBreak;
            return true;
        }

        Status appendLine(EditorState &state, const char *text, u16 length)
        {
            if (!text && length)
                return Status::InvalidByte;
            bool needsBreak = state.length && workspace[state.length - 1] != '\n';
            if (static_cast<u32>(state.length) + length + 1UL + (needsBreak ? 1UL : 0UL) > kMaxFileBytes)
                return Status::BufferFull;
            for (u16 index = 0; index < length; ++index)
            {
                u8 value = static_cast<u8>(text[index]);
                if (!utility::isTextByte(value) || value == '\n' || value == '\r')
                    return Status::InvalidByte;
            }
            if (state.insertedBreak != kNoOffset && state.length <= state.insertedBreak)
                state.insertedBreak = kNoOffset;
            if (needsBreak)
            {
                state.insertedBreak = state.length;
                workspace[state.length++] = '\n';
            }
            if (length)
                memcpy(workspace + state.length, text, length);
            state.length = static_cast<u16>(state.length + length);
            workspace[state.length++] = '\n';
            state.historyLength = state.length;
            return Status::Ok;
        }

        EditorControl parseEditorControl(const char *line, u16 length)
        {
            if (!line || length != 2 || line[0] != '^')
                return EditorControl::None;
            return strings::editorControl(line[1]);
        }

        void editor(const FilePath &path)
        {
            EditorState state;
            storage::FileEntry existing;
            if (storage::findFile(path.parent, path.name, &existing))
            {
                if (kernel::binaryInUse(existing.startPage))
                {
                    io::emitStatus(Status::FileBusy);
                    return;
                }
                if (!storage::readFile(existing, workspace, kMaxFileBytes, &state.length))
                {
                    io::emitStatus(Status::IoError);
                    return;
                }
                for (u16 index = 0; index < state.length; ++index)
                {
                    if (!utility::isTextByte(workspace[index]))
                    {
                        io::emitStatus(Status::NotText);
                        return;
                    }
                }
            }
            state.historyLength = state.length;
            io::separator();
            printEditorControls();
            printEditorLines(workspace, state.length);
            char line[kInputCapacity];
            bool done = false;
            while (!done)
            {
                io::numberedPrefix(lineCount(workspace, state.length));
                io::flush();
                u16 length = 0;
                Status status = io::readLine(line, sizeof(line), &length, InputMode::Editor);
                if (status != Status::Ok)
                {
                    io::emitStatus(status);
                    if (status == Status::IoError)
                        break;
                    continue;
                }
                EditorControl control = parseEditorControl(line, length);
                switch (control)
                {
                case EditorControl::Print:
                    if (state.length)
                        printEditorLines(workspace, state.length);
                    else
                        io::emitStatus(Status::Empty);
                    break;
                case EditorControl::Undo:
                    if (undoLine(state))
                    {
                        io::printChar('-');
                        io::newline();
                    }
                    else
                        io::emitStatus(Status::Empty);
                    break;
                case EditorControl::Redo:
                {
                    u16 number = lineCount(workspace, state.length);
                    u16 start = 0;
                    if (redoLine(state, &start))
                        printEditorLines(workspace + start, static_cast<u16>(state.length - start), number);
                    else
                        io::emitStatus(Status::Empty);
                    break;
                }
                case EditorControl::Clear:
                    state.length = 0;
                    io::printChar('-');
                    io::newline();
                    break;
                case EditorControl::Save:
                case EditorControl::SaveQuit:
                    status = storage::writeFile(path.parent, path.name, workspace, state.length);
                    emitResult(status, '+', path.name);
                    if (!storage::mounted || (status == Status::Ok && control == EditorControl::SaveQuit))
                        done = true;
                    break;
                case EditorControl::DiscardQuit:
                    done = true;
                    break;
                case EditorControl::None:
                    io::emitStatus(appendLine(state, line, length));
                    break;
                default:
                    io::emitStatus(Status::InvalidArgument);
                    break;
                }
            }
            io::separator();
        }

        Status classifyFile(const storage::FileEntry &entry, bool &text)
        {
            text = true;
            for (u16 index = 0; index < entry.length; ++index)
            {
                u8 value = 0;
                if (!storage::readFileByte(entry, index, &value))
                    return Status::IoError;
                if (!utility::isTextByte(value))
                {
                    text = false;
                    break;
                }
            }
            return Status::Ok;
        }

        void dumpFile(const storage::FileEntry &entry, bool preview)
        {
            u16 limit = entry.length;
            if (preview && limit > kPreviewLines * kDumpRowBytes)
                limit = kPreviewLines * kDumpRowBytes;
            dumpHex(&entry, limit);
        }

        void catFile(const char *path, bool preview)
        {
            storage::FileEntry entry;
            Status status = getFile(path, &entry);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return;
            }
            bool text = false;
            status = classifyFile(entry, text);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return;
            }
            if (!text)
            {
                dumpFile(entry, preview);
                return;
            }
            u8 lines = 0;
            u8 last = 0;
            u16 written = 0;
            for (u16 index = 0; index < entry.length; ++index)
            {
                u8 value = 0;
                if (!storage::readFileByte(entry, index, &value))
                {
                    if (written && last != '\n')
                        io::newline();
                    io::emitStatus(Status::IoError);
                    return;
                }
                io::printChar(static_cast<char>(value));
                last = value;
                ++written;
                if (preview && ((value == '\n' && ++lines >= kPreviewLines) || written >= kPreviewBytes))
                    break;
            }
            if (!written || last != '\n')
                io::newline();
        }

        void enterSafeMode()
        {
            workingDirectory = '/';
            safeMode = true;
            storage::mounted = false;
            driver::setWearTracking(false);
            kernel::init();
        }

        void commandFormat()
        {
            kernel::init();
            if (!storage::format())
            {
                enterSafeMode();
                io::emitStatus(Status::IoError);
                return;
            }
            clockInit();
            workingDirectory = '~';
            safeMode = false;
            io::emitStatus(Status::Ready);
        }

        void commandMakeDirectory(const char *argument)
        {
            if (!argument || strlen(argument) != 1 || !utility::isUpperLetter(argument[0]))
            {
                io::emitStatus(Status::InvalidArgument);
                return;
            }
            u8 directory = static_cast<u8>(argument[0]);
            emitResult(storage::makeDirectory(directory), '+', directory);
        }

        void commandTouch(const char *argument)
        {
            FilePath path;
            Status status = resolveFilePath(argument, &path);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return;
            }
            emitResult(storage::createFile(path.parent, path.name), '+', path.name);
        }

        void commandEdit(const CommandLine &command)
        {
            FilePath path;
            Status status = resolveFilePath(command.argOne, &path);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return;
            }
            if (!command.rest)
            {
                editor(path);
                return;
            }
            char *text = command.rest;
            size_t length = strlen(text);
            if (text[0] == '"')
            {
                if (length < 2 || text[length - 1] != '"')
                {
                    io::emitStatus(Status::InvalidArgument);
                    return;
                }
                ++text;
                length -= 2;
                text[length] = 0;
            }
            emitResult(storage::writeFile(path.parent, path.name, reinterpret_cast<const u8 *>(text), static_cast<u16>(length)), '+', path.name);
        }

        void commandChangeDirectory(const char *argument)
        {
            if (!argument)
            {
                workingDirectory = '~';
                return;
            }
            u8 directory = 0;
            if (!parseDirectoryPath(argument, workingDirectory, &directory))
                io::emitStatus(Status::InvalidPath);
            else if (!directoryExists(directory))
                io::emitStatus(Status::DirectoryNotFound);
            else
                workingDirectory = directory;
        }

        void commandList(const char *argument)
        {
            u8 directory = workingDirectory;
            if (argument && !parseDirectoryPath(argument, workingDirectory, &directory))
            {
                io::emitStatus(Status::InvalidPath);
                return;
            }
            if (!directoryExists(directory))
            {
                io::emitStatus(Status::DirectoryNotFound);
                return;
            }
            listDirectory(directory);
        }

        void commandRemove(const char *argument)
        {
            FilePath path;
            if (parseFilePath(argument, workingDirectory, &path))
            {
                emitResult(storage::deleteFile(path.parent, path.name), '-', path.name);
                return;
            }
            u8 directory = 0;
            if (parseDirectoryPath(argument, workingDirectory, &directory))
            {
                Status status = storage::removeDirectory(directory);
                emitResult(status, '-', directory);
                if (status == Status::Ok && directory == workingDirectory)
                    workingDirectory = '/';
                return;
            }
            io::emitStatus(Status::InvalidPath);
        }

        void commandMoveOrCopy(const CommandLine &command, bool copy)
        {
            FilePath source;
            FilePath destination;
            if (parseFilePath(command.argOne, workingDirectory, &source))
            {
                u8 directory = 0;
                if (parseDirectoryPath(command.argTwo, workingDirectory, &directory) && directory != '/')
                {
                    destination.parent = directory;
                    destination.name = source.name;
                }
                else if (!parseFilePath(command.argTwo, workingDirectory, &destination))
                {
                    io::emitStatus(Status::InvalidPath);
                    return;
                }
                emitResult(storage::moveOrCopyFile(source.parent, source.name, destination.parent, destination.name, copy), copy ? '=' : '>', destination.name);
                return;
            }
            if (!copy && strlen(command.argOne) == 1 && utility::isUpperLetter(command.argOne[0]) && strlen(command.argTwo) == 1 && utility::isUpperLetter(command.argTwo[0]))
            {
                u8 oldName = static_cast<u8>(command.argOne[0]);
                u8 newName = static_cast<u8>(command.argTwo[0]);
                Status status = storage::renameDirectory(oldName, newName);
                emitResult(status, '>', newName);
                if (status == Status::Ok && workingDirectory == oldName)
                    workingDirectory = newName;
                return;
            }
            io::emitStatus(Status::InvalidPath);
        }

        void printAssemblyError(Status status, const storage::FileEntry &source, u16 errorLine)
        {
            io::emitStatus(status);
            io::numberedPrefix(errorLine);
            u16 row = 0;
            for (u16 index = 0; index < source.length; ++index)
            {
                u8 value = 0;
                if (!storage::readFileByte(source, index, &value))
                    break;
                if (value == '\n')
                {
                    if (row == errorLine)
                        break;
                    ++row;
                }
                else if (row == errorLine && value != '\r')
                {
                    io::printChar(utility::isTextByte(value) ? static_cast<char>(value) : '?');
                }
            }
            io::newline();
            io::printFlashLine(strings::kErrorUnderline);
        }

        void commandProgram(const CommandLine &command)
        {
            storage::FileEntry source;
            Status status = getFile(command.argOne, &source);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return;
            }
            FilePath destination;
            status = resolveFilePath(command.argTwo, &destination);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return;
            }
            u16 sourceLength = 0;
            if (!storage::readFile(source, workspace, kMaxFileBytes, &sourceLength))
            {
                io::emitStatus(Status::IoError);
                return;
            }
            u16 binaryLength = 0;
            u16 errorLine = 0;
            status = assembler::assemble(workspace, sourceLength, workspace, kMaxFileBytes, &binaryLength, &errorLine);
            if (status != Status::Ok)
            {
                printAssemblyError(status, source, errorLine);
                return;
            }
            emitResult(storage::writeFile(destination.parent, destination.name, workspace, binaryLength), '+', destination.name);
        }

        bool commandGo(const char *argument, bool unlimited)
        {
            storage::FileEntry file;
            Status status = getFile(argument, &file);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return false;
            }
            bool text = false;
            status = classifyFile(file, text);
            if (status != Status::Ok || text)
            {
                io::emitStatus(status == Status::Ok ? Status::InvalidBinary : status);
                return false;
            }
            u16 processId = 0;
            status = kernel::startProcess(file, &processId);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return false;
            }
            io::printChar('#');
            io::printUnsigned(processId);
            io::newline();
            kernel::runLaunched(processId, unlimited);
            return true;
        }

        char processStateChar(kernel::ProcessState state)
        {
            switch (state)
            {
            case kernel::ProcessState::Runnable:
                return 'R';
            case kernel::ProcessState::Stopped:
                return 'T';
            case kernel::ProcessState::Dead:
                return 'D';
            default:
                return '-';
            }
        }

        void commandProcesses()
        {
            io::separator();
            bool found = false;
            for (u8 index = 0; index < kProcessCount; ++index)
            {
                const kernel::Process &process = kernel::processTable[index];
                if (process.state == kernel::ProcessState::Unallocated)
                    continue;
                io::printChar('#');
                io::printUnsigned(process.processId);
                io::printChar(' ');
                io::printChar(processStateChar(process.state));
                io::printChar(' ');
                io::printUnsigned(process.programCounter);
                io::printChar(' ');
                io::printUnsigned(process.totalTickCount);
                io::newline();
                found = true;
            }
            if (!found)
                io::emitStatus(Status::Empty);
            io::separator();
        }

        bool parsePid(const char *text, u16 *processId)
        {
            u32 value = 0;
            if (!processId || !utility::parseUnsigned(text, 0xFFFFUL, &value) || !value)
                return false;
            *processId = static_cast<u16>(value);
            return true;
        }

        void commandProcessInfo(const char *argument)
        {
            u16 processId = 0;
            if (!parsePid(argument, &processId))
            {
                io::emitStatus(Status::InvalidArgument);
                return;
            }
            const kernel::Process *process = kernel::findProcess(processId);
            if (!process)
            {
                io::emitStatus(Status::ProcessNotFound);
                return;
            }
            io::printChar('#');
            io::printUnsigned(process->processId);
            io::printChar(' ');
            io::printUnsigned(process->programCounter);
            io::printChar('/');
            io::printUnsigned(process->binaryLength / kInstructionBytes);
            io::printChar(' ');
            io::printUnsigned(process->totalTickCount);
            io::printChar(' ');
            io::printSigned(static_cast<s16>(process->exitCode));
            io::newline();
        }

        void sendSignal(const char *argument, kernel::Signal signal)
        {
            u16 processId = 0;
            if (!parsePid(argument, &processId))
            {
                io::emitStatus(Status::InvalidArgument);
                return;
            }
            io::emitStatus(kernel::setSignal(processId, signal));
        }

        void commandSignal(const CommandLine &command)
        {
            u32 value = 0;
            if (!utility::parseUnsigned(command.argOne, 255, &value))
            {
                io::emitStatus(Status::InvalidSignal);
                return;
            }
            kernel::Signal signal = static_cast<kernel::Signal>(value);
            if (!kernel::validSignal(signal))
            {
                io::emitStatus(Status::InvalidSignal);
                return;
            }
            sendSignal(command.argTwo, signal);
        }

        DispatchResult executeCommand(char *input)
        {
            CommandLine command = parseCommand(input);
            if (command.command == Command::Empty)
                return DispatchResult::ScheduleNext;
            if (command.command == Command::Unknown)
            {
                io::emitStatus(Status::UnknownCommand);
                return DispatchResult::ScheduleNext;
            }
            CommandSpec spec = commandSpec(command.command);
            if (safeMode && !spec.safe)
            {
                io::emitStatus(Status::SafeMode);
                return DispatchResult::ScheduleNext;
            }
            if (command.argCount < spec.minArgs)
            {
                io::emitStatus(Status::MissingArgument);
                return DispatchResult::ScheduleNext;
            }
            if (command.argCount > spec.maxArgs)
            {
                io::emitStatus(Status::ExtraArgument);
                return DispatchResult::ScheduleNext;
            }
            switch (command.command)
            {
            case Command::Help:
                printHelp(command.argOne);
                break;
            case Command::Version:
                io::printFlashLine(strings::kVersion);
                break;
            case Command::Uptime:
                io::printUnsigned(uptimeValue);
                io::newline();
                break;
            case Command::WriteCount:
                io::printChar('~');
                io::printUnsigned((driver::writeCount / kWearReportScale) * kWearReportScale);
                io::newline();
                break;
            case Command::WorkingDirectory:
                io::printChar(static_cast<char>(workingDirectory));
                io::newline();
                break;
            case Command::ChangeDirectory:
                commandChangeDirectory(command.argOne);
                break;
            case Command::List:
                commandList(command.argOne);
                break;
            case Command::MakeDirectory:
                commandMakeDirectory(command.argOne);
                break;
            case Command::Touch:
                commandTouch(command.argOne);
                break;
            case Command::Edit:
                commandEdit(command);
                break;
            case Command::Cat:
                catFile(command.argOne, false);
                break;
            case Command::Less:
                catFile(command.argOne, true);
                break;
            case Command::Move:
                commandMoveOrCopy(command, false);
                break;
            case Command::Copy:
                commandMoveOrCopy(command, true);
                break;
            case Command::Remove:
                commandRemove(command.argOne);
                break;
            case Command::Echo:
                io::printLine(command.rest);
                break;
            case Command::DiskFree:
                showStorage();
                break;
            case Command::DiskDump:
                dumpHex(nullptr, kEepromSize);
                break;
            case Command::NewSystem:
                commandFormat();
                break;
            case Command::Program:
                commandProgram(command);
                break;
            case Command::Go:
                return commandGo(command.argOne, false) ? DispatchResult::SliceExecuted : DispatchResult::ScheduleNext;
            case Command::Zen:
                return commandGo(command.argOne, true) ? DispatchResult::SliceExecuted : DispatchResult::ScheduleNext;
            case Command::Processes:
                commandProcesses();
                break;
            case Command::ProcessInfo:
                commandProcessInfo(command.argOne);
                break;
            case Command::Exit:
                sendSignal(command.argOne, kernel::Signal::Term);
                break;
            case Command::Kill:
                sendSignal(command.argOne, kernel::Signal::Kill);
                break;
            case Command::Signal:
                commandSignal(command);
                break;
            case Command::On:
                driver::checkpoint();
                rebootRequested = true;
                break;
            case Command::Off:
                driver::checkpoint();
                io::emitStatus(Status::Off);
                running = false;
                break;
            default:
                io::emitStatus(Status::UnknownCommand);
                break;
            }
            return DispatchResult::ScheduleNext;
        }

        void boot(bool restarted = false)
        {
            clockInit();
            kernel::init();
            workingDirectory = '~';
            safeMode = !storage::init();
            if (safeMode)
                enterSafeMode();
            running = true;
            if (restarted && !safeMode)
                io::emitStatus(Status::Ready);
            if (!safeMode && driver::takeWearWarning())
                io::emitStatus(Status::WearWarning);
        }

        void printPrompt()
        {
            if (!safeMode)
                io::printChar(static_cast<char>(workingDirectory));
            io::printChar(safeMode ? '#' : '$');
            io::printChar(' ');
            io::flush();
        }

        void shellOnce()
        {
            updateClock();
            printPrompt();
            char line[kInputCapacity];
            u16 length = 0;
            Status status = io::readLine(line, sizeof(line), &length);
            updateClock();
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return;
            }
            DispatchResult dispatch = executeCommand(line);
            if (!safeMode && !storage::mounted)
                enterSafeMode();
            if (!safeMode && workingDirectory != '/' && workingDirectory != '~' && !storage::directoryExists(workingDirectory))
                workingDirectory = '/';
            if (dispatch == DispatchResult::ScheduleNext && running && !safeMode && !rebootRequested)
                kernel::runQuantum();
            updateClock();
            if (driver::takeWearWarning())
                io::emitStatus(Status::WearWarning);
        }

        void offOnce()
        {
            printPrompt();
            char line[kInputCapacity];
            u16 length = 0;
            Status status = io::readLine(line, sizeof(line), &length);
            if (status != Status::Ok)
            {
                io::emitStatus(status);
                return;
            }
            char *command = utility::trim(line);
            if (!*command)
                return;
            if (findCommand(command) == Command::On)
            {
                driver::checkpoint();
                rebootRequested = true;
            }
            else
                io::emitStatus(Status::OnRequired);
        }

        void loopOnce()
        {
            updateClock();
            if (rebootRequested)
            {
                rebootRequested = false;
                boot(true);
            }
            if (running)
                shellOnce();
            else
                offOnce();
        }

    }

    void initialize()
    {
        Serial.begin(kSerialBaud);
        while (!Serial)
        {
        }
        ::delay(kStartupDelayMs);
        io::printFlashLine(strings::kHello);
        system::boot();
    }

    void run()
    {
        system::loopOnce();
    }

}
