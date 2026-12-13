// obfusvb_interactive.cpp

// Multi-Language Rename Obfuscator — v3.1

// Dual symbol source: embedded resources extracted to <exeDir>\elements\ (default),

// or generate-from-system via dumpbin+PowerShell (dev machine only).



#define UNICODE

#define _UNICODE

#define _WIN32_WINNT 0x0601

#define NOMINMAX   // avoid windows.h's min/max macros clashing with <algorithm> and <gdiplus.h>



#include <windows.h>

#include <windowsx.h>

#include <commctrl.h>

#include <richedit.h>

#include <shlobj.h>

#include <shellapi.h>

#include <uxtheme.h>

#include <iostream>

#include <fstream>

#include <sstream>

#include <string>

#include <vector>

#include <map>

#include <set>

#include <random>

#include <regex>

#include <algorithm>

#include <cctype>

#include <cstdint>

#include <ctime>

#include <memory>

#include <functional>

#include <tuple>

#include <thread>

#include <atomic>

#include <cmath>

#include <cstdlib>

#include <wincrypt.h>



// GDI+ is used only by the SYMBOL-SOURCE ALERT TOAST further down.

#include <gdiplus.h>



#pragma comment(lib, "user32.lib")

#pragma comment(lib, "gdi32.lib")

#pragma comment(lib, "comdlg32.lib")

#pragma comment(lib, "comctl32.lib")

#pragma comment(lib, "ole32.lib")

#pragma comment(lib, "shell32.lib")

#pragma comment(lib, "gdiplus.lib")

#pragma comment(lib, "msimg32.lib")

#pragma comment(lib, "uxtheme.lib")

#pragma comment(lib, "advapi32.lib")

#pragma comment(lib, "crypt32.lib")



using namespace std;



const int MIN_NAME_LEN = 16;

const int MAX_NAME_LEN = 32;



static const wchar_t* kElemWin32Exports = L"win32_exports.txt";

static const wchar_t* kElemWin32Libs = L"win32_libs.txt";

static const wchar_t* kElemStlHeaders = L"stl_headers.txt";

static const wchar_t* kElemNetAssemblies = L"net_assemblies.txt";

static const wchar_t* kElemManifest = L"manifest.json";



#define RES_WIN32_EXPORTS  1

#define RES_WIN32_LIBS     2

#define RES_STL_HEADERS    3

#define RES_NET_ASSEMBLIES 4

#define RES_MANIFEST       5



// ============================================================================

// THEME

// ============================================================================

const COLORREF CLR_BG = RGB(6, 30, 15);

const COLORREF CLR_BG_LO = RGB(2, 12, 6);

const COLORREF CLR_CARD = RGB(0, 0, 0);

const COLORREF CLR_CARD_TOP = RGB(8, 52, 26);

const COLORREF CLR_CARD_BOTTOM = RGB(3, 26, 13);

const COLORREF CLR_CARD_HI = RGB(4, 14, 6);

const COLORREF CLR_CTRL_BG = CLR_BG;

const COLORREF CLR_BORDER = RGB(0, 70, 25);

const COLORREF CLR_BORDER_HI = RGB(0, 255, 65);

const COLORREF CLR_TEXT = RGB(0, 255, 65);

const COLORREF CLR_TEXT_DIM = RGB(0, 130, 40);

const COLORREF CLR_TEXT_BRIGHT = RGB(170, 255, 170);

const COLORREF CLR_ACCENT = RGB(57, 255, 20);

const COLORREF CLR_ACCENT_DIM = RGB(0, 150, 50);

const COLORREF CLR_SUCCESS = RGB(57, 255, 20);

const COLORREF CLR_ERROR = RGB(255, 60, 60);

const COLORREF CLR_WARN = RGB(220, 255, 0);

const COLORREF CLR_INFO = RGB(0, 255, 180);

const COLORREF CLR_LOG_BG = CLR_CTRL_BG;

const COLORREF CLR_EDIT_BG = RGB(0, 58, 24);

const COLORREF CLR_EDIT_BG_OFF = RGB(0, 40, 17);

const COLORREF CLR_BTN_PRIMARY = RGB(0, 50, 18);

const COLORREF CLR_BTN_PRIMARY_H = RGB(0, 90, 32);

const COLORREF CLR_BTN_ACTION = RGB(0, 90, 32);

const COLORREF CLR_BTN_ACTION_H = RGB(57, 255, 20);

const COLORREF CLR_SEG_OFF = RGB(0, 20, 8);

const COLORREF CLR_SEG_ON = RGB(0, 170, 55);



// ============================================================================

// LANGUAGE

// ============================================================================

enum class Lang { VB, CSharp, Cpp };

static const wchar_t* langName(Lang l) {

    switch (l) {

    case Lang::VB: return L"VB.NET";

    case Lang::CSharp: return L"C#";

    case Lang::Cpp: return L"C++";

    }

    return L"";

}



// ============================================================================
// RESERVED SETS
// ============================================================================
static const set<wstring> VB_KEYWORDS = {
    L"AddHandler", L"AddressOf", L"Alias", L"And", L"AndAlso", L"As", L"Boolean",
    L"ByRef", L"Byte", L"ByVal", L"Call", L"Case", L"Catch", L"CBool", L"CByte",
    L"CChar", L"CDate", L"CDbl", L"CDec", L"Char", L"CInt", L"Class", L"CLng",
    L"CObj", L"Const", L"Continue", L"CSByte", L"CShort", L"CSng", L"CStr",
    L"CType", L"CUInt", L"CULng", L"CUShort", L"Date", L"Decimal", L"Declare",
    L"Default", L"Delegate", L"Dim", L"DirectCast", L"Do", L"Double", L"Each",
    L"Else", L"ElseIf", L"End", L"EndIf", L"Enum", L"Erase", L"Error", L"Event",
    L"Exit", L"False", L"Finally", L"For", L"Friend", L"Function", L"Get",
    L"GetType", L"GetXMLNamespace", L"Global", L"GoSub", L"GoTo", L"Handles",
    L"If", L"Implements", L"Imports", L"In", L"Inherits", L"Integer", L"Interface",
    L"Is", L"IsNot", L"Let", L"Lib", L"Like", L"Long", L"Loop", L"Me", L"Mod",
    L"Module", L"MustInherit", L"MustOverride", L"MyBase", L"MyClass", L"Namespace",
    L"Narrowing", L"New", L"Next", L"Not", L"Nothing", L"NotInheritable",
    L"NotOverridable", L"Object", L"Of", L"On", L"Operator", L"Option", L"Optional",
    L"Or", L"OrElse", L"Overloads", L"Overridable", L"Overrides", L"ParamArray",
    L"Partial", L"Private", L"Property", L"Protected", L"Public", L"RaiseEvent",
    L"ReadOnly", L"ReDim", L"RemoveHandler", L"Resume", L"Return", L"SByte", L"Select",
    L"Set", L"Shadows", L"Shared", L"Short", L"Single", L"Static", L"Step", L"Stop",
    L"String", L"Structure", L"Sub", L"SyncLock", L"Then", L"Throw", L"To", L"True",
    L"Try", L"TryCast", L"TypeOf", L"UInteger", L"ULong", L"UShort", L"Using",
    L"Variant", L"Wend", L"When", L"While", L"Widening", L"With", L"WithEvents",
    L"WriteOnly", L"Xor"
};

static const set<wstring> DOTNET_TYPES = {
    L"HttpClient", L"HttpResponseMessage", L"ManagementObjectSearcher",
    L"ManagementObject", L"NetworkInterface", L"Screen", L"Registry",
    L"RegistryKey", L"Timer", L"Form", L"Point", L"MessageBox", L"MessageBoxButtons",
    L"MessageBoxIcon", L"DialogResult", L"Environment", L"Convert", L"Encoding",
    L"File", L"Directory", L"Path", L"StreamWriter", L"StreamReader", L"MemoryStream",
    L"CryptoStream", L"AesCryptoServiceProvider", L"HMACSHA256", L"ICryptoTransform",
    L"Task", L"JObject", L"JsonConvert", L"Process", L"Application",
    L"Win32_Processor", L"Win32_BIOS", L"Win32_BaseBoard", L"Win32_ComputerSystemProduct",
    L"Win32_SystemEnclosure", L"Win32_ComputerSystem", L"Win32_PhysicalMemory",
    L"SpecialFolder", L"Graphics", L"PaintEventArgs", L"Color", L"Font", L"Brush",
    L"Pen", L"SolidBrush", L"Rectangle", L"Size", L"Padding", L"DockStyle",
    L"AnchorStyles", L"ContentAlignment", L"FormStartPosition", L"BorderStyle",
    L"FlatStyle", L"ImageLayout", L"DateTime", L"TimeSpan", L"Guid", L"Random",
    L"BitConverter", L"StringBuilder", L"Regex", L"Match", L"MatchCollection",
    L"Group", L"Capture", L"Uri", L"WebClient", L"WebRequest", L"WebResponse",
    L"HttpWebRequest", L"HttpWebResponse", L"Cookie", L"CookieContainer",
    L"WebHeaderCollection", L"NameValueCollection", L"Thread", L"ThreadPool",
    L"CancellationToken", L"CancellationTokenSource", L"Parallel", L"Enumerable",
    L"List", L"Dictionary", L"HashSet", L"Queue", L"Stack", L"SortedList",
    L"SortedDictionary", L"ConcurrentDictionary", L"ConcurrentQueue",
    L"ConcurrentBag", L"ObservableCollection", L"BindingList", L"DataTable",
    L"DataRow", L"DataColumn", L"DataSet", L"DataView", L"BindingSource",
    L"BindingNavigator", L"ToolStrip", L"MenuStrip", L"StatusStrip",
    L"ContextMenuStrip", L"ToolStripMenuItem", L"ToolStripSeparator",
    L"OpenFileDialog", L"SaveFileDialog", L"FolderBrowserDialog", L"ColorDialog",
    L"FontDialog", L"PrintDialog", L"PrintDocument", L"PrintPreviewDialog",
    L"PageSetupDialog", L"BackgroundWorker", L"ProgressBar", L"TrackBar",
    L"NumericUpDown", L"DomainUpDown", L"DateTimePicker", L"MonthCalendar",
    L"PictureBox", L"Image", L"Bitmap", L"Icon", L"Cursor", L"Clipboard",
    L"DataObject", L"DragEventArgs", L"KeyEventArgs", L"MouseEventArgs",
    L"KeyPressEventArgs", L"PreviewKeyDownEventArgs", L"LayoutEventArgs",
    L"FormClosingEventArgs", L"FormClosedEventArgs", L"CancelEventArgs",
    L"EventHandler", L"Action", L"Func", L"Predicate", L"Comparison",
    L"Converter", L"Nullable", L"Tuple", L"ValueTuple", L"Lazy", L"WeakReference",
    L"GC", L"AppDomain", L"Assembly", L"Type", L"MethodInfo", L"PropertyInfo",
    L"FieldInfo", L"ConstructorInfo", L"ParameterInfo", L"MemberInfo",
    L"Attribute", L"FlagsAttribute", L"ObsoleteAttribute", L"SerializableAttribute",
    L"Debugger", L"Debug", L"Trace", L"TraceSource", L"TraceListener",
    L"PerformanceCounter", L"ProcessStartInfo", L"ProcessModule",
    L"FileVersionInfo", L"DriveInfo", L"FileInfo", L"DirectoryInfo",
    L"FileSystemInfo", L"PathTooLongException", L"FileNotFoundException",
    L"DirectoryNotFoundException", L"IOException", L"UnauthorizedAccessException",
    L"SecurityException", L"CryptographicException",
    L"CryptographicUnexpectedOperationException", L"HashAlgorithm", L"MD5",
    L"SHA1", L"SHA256", L"SHA384", L"SHA512", L"RSA", L"DSA", L"ECDSA",
    L"RandomNumberGenerator", L"Rijndael", L"DES", L"TripleDES", L"RC2",
    L"ProtectedData", L"ProtectedMemory", L"SecureString", L"WindowsIdentity",
    L"WindowsPrincipal", L"GenericIdentity", L"GenericPrincipal", L"IIdentity",
    L"IPrincipal", L"ClaimsPrincipal", L"ClaimsIdentity", L"Claim",
    L"Authentication", L"Authorization", L"PrincipalPermission",
    L"SecurityPermission", L"FileIOPermission", L"RegistryPermission",
    L"EnvironmentPermission", L"UIPermission", L"ReflectionPermission",
    L"SocketPermission", L"WebPermission", L"DnsPermission",
    L"SqlClientPermission", L"OleDbPermission", L"OdbcPermission",
    L"OraclePermission", L"Control", L"UserControl", L"ContainerControl",
    L"ScrollableControl", L"Panel", L"FlowLayoutPanel", L"TableLayoutPanel",
    L"SplitContainer", L"SplitterPanel", L"TabControl", L"TabPage", L"GroupBox",
    L"Label", L"Button", L"TextBox", L"ComboBox", L"ListBox", L"CheckedListBox",
    L"ListView", L"TreeView", L"DataGridView", L"DataGridViewCell",
    L"DataGridViewRow", L"DataGridViewColumn", L"CheckBox", L"RadioButton",
    L"ToolTip", L"ErrorProvider", L"HelpProvider", L"ImageList", L"NotifyIcon",
    L"ContextMenu", L"MainMenu", L"MenuItem", L"StatusBar", L"ToolBar",
    L"HScrollBar", L"VScrollBar", L"RichTextBox", L"MaskedTextBox",
    L"LinkLabel", L"Forms", L"MouseButtons", L"Keys", L"EventArgs",
    L"Windows", L"System", L"Drawing", L"Text", L"IO",
    L"Net", L"Security", L"Reflection", L"Runtime",
    L"InteropServices", L"CompilerServices", L"Serialization",
    L"Xml", L"Data", L"Diagnostics", L"Globalization",
    L"Resources", L"Configuration", L"Collections", L"Generic",
    L"Threading", L"Tasks", L"Linq",
    L"IEnumerable", L"IEnumerator", L"IDisposable", L"IComparable",
    L"IEquatable", L"IList", L"ICollection", L"IDictionary",
    L"Component", L"Container", L"Marshal", L"GCHandle",
    L"IntPtr", L"UIntPtr", L"Exception", L"ArgumentException",
    L"InvalidOperationException", L"NullReferenceException",
    L"ArgumentNullException", L"ArgumentOutOfRangeException",
    L"FormatException", L"OverflowException", L"IndexOutOfRangeException",
    L"KeyNotFoundException", L"NotSupportedException", L"NotImplementedException",
    L"ObjectDisposedException", L"StackOverflowException", L"OutOfMemoryException",
    L"DivideByZeroException", L"ArithmeticException", L"SystemException",
    L"AccessViolationException", L"AppDomainUnloadedException",
    L"BadImageFormatException", L"CannotUnloadAppDomainException",
    L"ContextMarshalException", L"DataMisalignedException",
    L"ExecutionEngineException", L"InsufficientExecutionStackException",
    L"InsufficientMemoryException", L"InvalidCastException",
    L"InvalidProgramException", L"MemberAccessException",
    L"MissingFieldException", L"MissingMemberException",
    L"MissingMethodException", L"MulticastNotSupportedException",
    L"NotFiniteNumberException", L"OperationCanceledException",
    L"PlatformNotSupportedException", L"RankException",
    L"ReflectionTypeLoadException", L"TargetException",
    L"TargetInvocationException", L"TargetParameterCountException",
    L"TimeoutException", L"TypeAccessException", L"TypeInitializationException",
    L"TypeLoadException", L"TypeUnloadedException",
    L"UriFormatException", L"WaitHandleCannotBeOpenedException",
    L"AbandonedMutexException", L"SemaphoreFullException",
    L"SynchronizationLockException", L"ThreadAbortException",
    L"ThreadInterruptedException", L"ThreadStartException",
    L"ThreadStateException", L"BarrierPostPhaseException",
    L"LockRecursionException", L"HostProtectionException",
    L"PolicyException", L"VerificationException",
    L"XmlException", L"XmlSchemaException", L"XmlSyntaxException",
    L"XPathException", L"XsltException", L"XsltCompileException",
    L"ConstraintException", L"DataException", L"DBConcurrencyException",
    L"DeletedRowInaccessibleException", L"DuplicateNameException",
    L"EvaluateException", L"InvalidConstraintException",
    L"InvalidExpressionException", L"MissingPrimaryKeyException",
    L"NoNullAllowedException", L"ReadOnlyException",
    L"RowNotInTableException", L"StrongTypingException",
    L"SyntaxErrorException", L"TypedDataSetGeneratorException",
    L"VersionNotFoundException", L"SqlException", L"SqlAlreadyFilledException",
    L"SqlNotFilledException", L"SqlTypeException", L"OleDbException",
    L"OdbcException", L"OracleException", L"OracleNullValueException",
    L"OracleTruncateException", L"OracleTypeException", L"OracleWarningException",
    L"SocketException", L"NetworkInformationException",
    L"PingException", L"ProtocolViolationException", L"WebException",
    L"HttpListenerException", L"SmtpException", L"SmtpFailedRecipientException",
    L"SmtpFailedRecipientsException",
    L"FtpWebRequest", L"FtpWebResponse", L"HttpListener", L"HttpListenerContext",
    L"HttpListenerRequest", L"HttpListenerResponse", L"HttpRequest", L"HttpResponse",
    L"MailMessage", L"MailAddress", L"Attachment", L"SmtpClient",
    L"NetworkCredential", L"CredentialCache", L"ServicePoint", L"ServicePointManager",
    L"IPHostEntry", L"IPAddress", L"IPEndPoint", L"Dns", L"Ping", L"PingReply",
    L"PingOptions", L"PhysicalAddress", L"UnicastIPAddressInformation",
    L"MulticastIPAddressInformation", L"IPAddressInformation", L"IPInterfaceProperties",
    L"IPv4InterfaceProperties", L"IPv6InterfaceProperties", L"TcpConnectionInformation",
    L"TcpStatistics", L"UdpStatistics", L"IPGlobalProperties", L"IPGlobalStatistics",
    L"IcmpV4Statistics", L"IcmpV6Statistics",
    L"UdpConnectionInformation", L"ComponentModel", L"Design",
    L"TypeDescriptor", L"PropertyDescriptor", L"EventDescriptor", L"MemberDescriptor",
    L"TypeConverterAttribute", L"TypeDescriptionProviderAttribute",
    L"PropertyTabAttribute", L"DesignerAttribute", L"DesignerCategoryAttribute",
    L"DefaultEventAttribute", L"DefaultPropertyAttribute", L"DescriptionAttribute",
    L"CategoryAttribute", L"BrowsableAttribute", L"BindableAttribute",
    L"ReadOnlyAttribute", L"LocalizableAttribute", L"AmbientValueAttribute",
    L"DefaultValueAttribute", L"DesignerSerializationVisibilityAttribute",
    L"EditorAttribute", L"EditorBrowsableAttribute", L"NotifyParentPropertyAttribute",
    L"ParenthesizePropertyNameAttribute", L"PasswordPropertyTextAttribute",
    L"RefreshPropertiesAttribute", L"RecommendedAsConfigurableAttribute",
    L"ImmutableObjectAttribute", L"MergablePropertyAttribute",
    L"DefaultBindingPropertyAttribute", L"ComplexBindingPropertiesAttribute",
    L"LookupBindingPropertiesAttribute", L"AttributeProviderAttribute",
    L"SettingsBindableAttribute", L"TypeConverter", L"Editor", L"Designer",
    L"ToolboxItem", L"ToolboxItemFilterAttribute", L"Install",
    L"RunInstaller", L"ServiceInstaller", L"EventLogInstaller",
    L"PerformanceCounterInstaller", L"LicenseProvider", L"ComponentEditor",
    L"UITypeEditor", L"ListBindableAttribute", L"ListChangedEventArgs",
    L"AddingNewEventArgs", L"PropertyChangedEventArgs", L"HandledEventArgs",
    L"InvalidateEventArgs", L"DrawItemEventArgs", L"MeasureItemEventArgs",
    L"SearchForVirtualItemEventArgs", L"ColumnClickEventArgs", L"ItemCheckEventArgs",
    L"ItemCheckedEventArgs", L"ItemDragEventArgs", L"NodeLabelEditEventArgs",
    L"TreeViewCancelEventArgs", L"TreeViewEventArgs",
    L"WebBrowserNavigatingEventArgs", L"WebBrowserNavigatedEventArgs",
    L"WebBrowserDocumentCompletedEventArgs", L"WebBrowserDocumentTitleChangedEventArgs",
    L"WebBrowserProgressChangedEventArgs", L"HtmlElementEventArgs",
    L"HtmlElementErrorEventArgs", L"HtmlElementCollection",
    L"HtmlWindowCollection", L"HtmlHistory", L"HtmlElement",
    L"HtmlWindow", L"HtmlDocument", L"HtmlAttributeCollection",
    L"HtmlAttribute", L"HtmlElementEventHandler", L"HtmlElementErrorEventHandler"
};

static const set<wstring> CSHARP_KEYWORDS = {
    L"abstract", L"as", L"base", L"bool", L"break", L"byte", L"case", L"catch",
    L"char", L"checked", L"class", L"const", L"continue", L"decimal", L"default",
    L"delegate", L"do", L"double", L"else", L"enum", L"event", L"explicit",
    L"extern", L"false", L"finally", L"fixed", L"float", L"for", L"foreach",
    L"goto", L"if", L"implicit", L"in", L"int", L"interface", L"internal",
    L"is", L"lock", L"long", L"namespace", L"new", L"null", L"object",
    L"operator", L"out", L"override", L"params", L"private", L"protected",
    L"public", L"readonly", L"ref", L"return", L"sbyte", L"sealed", L"short",
    L"sizeof", L"stackalloc", L"static", L"string", L"struct", L"switch",
    L"this", L"throw", L"true", L"try", L"typeof", L"uint", L"ulong",
    L"unchecked", L"unsafe", L"ushort", L"using", L"virtual", L"void",
    L"volatile", L"while", L"var", L"dynamic", L"async", L"await", L"yield",
    L"partial", L"get", L"set", L"value", L"nameof", L"where", L"select",
    L"from", L"group", L"into", L"orderby", L"join", L"let", L"on", L"equals",
    L"ascending", L"descending", L"global", L"add", L"remove", L"alias",
    L"when", L"with", L"record", L"init", L"required", L"nint", L"nuint",
    // C# pattern combinators are contextual keywords. Renaming "not" turns
    // `is not { }` into an unrelated type pattern and reverses null checks.
    L"not", L"and", L"or", L"file", L"scoped", L"unmanaged", L"notnull",
    L"allows", L"field", L"extension", L"var",
    L"Main"
};

static const set<wstring> CPP_KEYWORDS = {
    L"alignas", L"alignof", L"and", L"and_eq", L"asm", L"auto", L"bitand",
    L"bitor", L"bool", L"break", L"case", L"catch", L"char", L"char8_t",
    L"char16_t", L"char32_t", L"class", L"compl", L"concept", L"const",
    L"consteval", L"constexpr", L"constinit", L"const_cast", L"continue",
    L"co_await", L"co_return", L"co_yield", L"decltype", L"default",
    L"delete", L"do", L"double", L"dynamic_cast", L"else", L"enum",
    L"explicit", L"export", L"extern", L"false", L"float", L"for",
    L"friend", L"goto", L"if", L"inline", L"int", L"long", L"mutable",
    L"namespace", L"new", L"noexcept", L"not", L"not_eq", L"nullptr",
    L"operator", L"or", L"or_eq", L"private", L"protected", L"public",
    L"register", L"reinterpret_cast", L"requires", L"return", L"short",
    L"signed", L"sizeof", L"static", L"static_assert", L"static_cast",
    L"struct", L"switch", L"template", L"this", L"thread_local", L"throw",
    L"true", L"try", L"typedef", L"typeid", L"typename", L"union",
    L"unsigned", L"using", L"virtual", L"void", L"volatile", L"wchar_t",
    L"while", L"xor", L"xor_eq", L"override", L"final", L"main", L"WinMain",
    L"wWinMain", L"DllMain"
};

static const set<wstring> CPP_STD_TYPES = {
    L"std", L"string", L"wstring", L"vector", L"map", L"unordered_map",
    L"set", L"unordered_set", L"pair", L"tuple", L"list", L"deque", L"queue",
    L"stack", L"array", L"shared_ptr", L"unique_ptr", L"weak_ptr", L"function",
    L"optional", L"variant", L"any", L"cout", L"cin", L"cerr", L"wcout",
    L"wcin", L"wcerr", L"endl", L"ostream", L"istream", L"stringstream",
    L"wstringstream", L"ostringstream", L"istringstream", L"size_t",
    L"ptrdiff_t", L"int8_t", L"int16_t", L"int32_t", L"int64_t", L"uint8_t",
    L"uint16_t", L"uint32_t", L"uint64_t", L"FILE", L"NULL", L"DWORD",
    L"WORD", L"BYTE", L"LPCWSTR", L"LPWSTR", L"LPCSTR", L"LPSTR", L"HANDLE",
    L"HWND", L"HINSTANCE", L"HDC", L"HBRUSH", L"HPEN", L"HFONT", L"HICON",
    L"HCURSOR", L"HMENU", L"HMODULE", L"WPARAM", L"LPARAM", L"LRESULT",
    L"BOOL", L"TRUE", L"FALSE", L"UINT", L"ULONG", L"LONG", L"COLORREF",
    L"RECT", L"POINT", L"SIZE", L"MSG", L"WNDCLASSEX", L"PAINTSTRUCT",
    L"CALLBACK", L"WINAPI", L"APIENTRY", L"VOID", L"CHAR", L"WCHAR",
    L"INT", L"UINT8", L"UINT16", L"UINT32", L"UINT64", L"INT8", L"INT16",
    L"INT32", L"INT64", L"nullptr_t"
};

static const set<wstring> CPP_RESERVED_MEMBERS = {
    L"detach", L"join", L"joinable", L"get_id", L"native_handle",
    L"lock", L"unlock", L"try_lock", L"notify_one", L"notify_all", L"wait",
    L"wait_for", L"wait_until", L"owns_lock", L"get_future", L"set_value",
    L"set_exception", L"set_value_at_thread_exit", L"set_exception_at_thread_exit",
    L"valid", L"share",
    L"now", L"time_since_epoch", L"count", L"duration_cast",
    L"seconds", L"milliseconds", L"minutes", L"hours",
    L"nanoseconds", L"microseconds",
    L"steady_clock", L"system_clock", L"high_resolution_clock",
    L"binary", L"trunc", L"app", L"ate", L"in", L"out",
    L"open", L"close", L"is_open", L"good", L"bad", L"fail", L"eof",
    L"clear", L"seekg", L"seekp", L"tellg", L"tellp",
    L"read", L"write", L"get", L"put", L"getline", L"ignore",
    L"peek", L"unget", L"flush", L"sync",
    L"c_str", L"append", L"assign", L"substr", L"compare", L"resize",
    L"reserve", L"shrink_to_fit", L"copy", L"starts_with", L"ends_with",
    L"find_first_of", L"find_last_of", L"find_first_not_of",
    L"find_last_not_of", L"rfind", L"replace", L"to_string", L"to_wstring",
    L"push_back", L"pop_back", L"push_front", L"pop_front",
    L"emplace", L"emplace_back", L"emplace_front",
    L"try_emplace", L"insert_or_assign", L"erase", L"insert",
    L"capacity", L"begin", L"end", L"cbegin", L"cend",
    L"rbegin", L"rend", L"crbegin", L"crend",
    L"size", L"empty", L"front", L"back", L"at", L"data", L"find",
    L"contains", L"swap", L"merge", L"extract", L"keys", L"values",
    L"lower_bound", L"upper_bound", L"equal_range", L"key_comp", L"value_comp",
    L"reset", L"release", L"use_count", L"unique",
    L"owner_before", L"expired", L"make_shared", L"make_unique",
    L"has_value", L"value", L"value_or", L"index",
    L"holds_alternative", L"get_if", L"any_cast",
    L"target", L"target_type",
    L"path", L"filename", L"stem", L"extension", L"parent_path",
    L"root_name", L"root_directory", L"root_path", L"relative_path",
    L"is_absolute", L"is_relative", L"lexically_normal", L"lexically_relative",
    L"lexically_proximate", L"u8string", L"u16string", L"u32string",
    L"generic_string", L"generic_wstring", L"generic_u8string",
    L"replace_filename", L"replace_extension", L"remove_filename",
    L"has_filename", L"has_stem", L"has_extension", L"has_parent_path",
    L"has_root_path", L"has_root_name", L"has_root_directory", L"has_relative_path",
    L"is_regular_file", L"is_directory", L"is_symlink", L"is_block_file",
    L"is_character_file", L"is_fifo", L"is_socket", L"is_other", L"exists",
    L"file_size", L"hard_link_count", L"last_write_time", L"permissions",
    L"status", L"symlink_status", L"canonical", L"weakly_canonical",
    L"absolute", L"relative", L"proximate", L"copy_file", L"copy_symlink",
    L"create_directory", L"create_directories", L"create_hard_link",
    L"create_symlink", L"create_directory_symlink", L"current_path",
    L"remove", L"remove_all", L"rename", L"resize_file", L"space",
    L"temp_directory_path", L"directory_iterator", L"recursive_directory_iterator",
    L"increment", L"decrement",
    L"Internal", L"InternalHigh", L"Offset", L"OffsetHigh", L"hEvent",
    L"NextEntryOffset", L"Action", L"FileNameLength", L"FileName",
    L"dwFileAttributes", L"ftCreationTime", L"ftLastAccessTime",
    L"ftLastWriteTime", L"nFileSizeHigh", L"nFileSizeLow",
    L"dwReserved0", L"dwReserved1", L"cFileName", L"cAlternateFileName",
    L"style", L"lpfnWndProc", L"cbClsExtra", L"cbWndExtra",
    L"hInstance", L"hIcon", L"hCursor", L"hbrBackground", L"lpszMenuName",
    L"lpszClassName", L"hIconSm", L"cbSize",
    L"hwnd", L"message", L"wParam", L"lParam", L"time", L"pt",
    L"hdc", L"fErase", L"rcPaint", L"fRestore", L"fIncUpdate", L"rgbReserved",
    L"left", L"top", L"right", L"bottom", L"x", L"y", L"cx", L"cy",
    L"cb", L"lpReserved", L"lpDesktop", L"lpTitle", L"dwX", L"dwY",
    L"dwXSize", L"dwYSize", L"dwXCountChars", L"dwYCountChars",
    L"dwFillAttribute", L"dwFlags", L"wShowWindow", L"cbReserved2",
    L"lpReserved2", L"hStdInput", L"hStdOutput", L"hStdError",
    L"hProcess", L"hThread", L"dwProcessId", L"dwThreadId",
    L"fMask", L"lpVerb", L"lpFile", L"lpParameters", L"lpDirectory",
    L"nShow", L"hInstApp", L"lpIDList", L"lpClass", L"hkeyClass",
    L"dwHotKey", L"hMonitor",
    L"nLength", L"lpSecurityDescriptor", L"bInheritHandle",
    L"Revision", L"Sbz1", L"Control", L"Owner", L"Group", L"Sacl", L"Dacl",
    L"PrivilegeCount", L"Privileges", L"Luid", L"Attributes",
    L"dwServiceType", L"dwCurrentState", L"dwControlsAccepted",
    L"dwWin32ExitCode", L"dwServiceSpecificExitCode", L"dwCheckPoint",
    L"dwWaitHint", L"dwServiceFlags",
    L"Start", L"Stop", L"GetDefaultDomain", L"CreateLogicalThreadState",
    L"DeleteLogicalThreadState", L"SwitchInLogicalThreadState",
    L"SwitchOutLogicalThreadState", L"LocksHeldByLogicalThread",
    L"MapFile", L"GetConfiguration", L"GetRuntime", L"GetInterface",
    L"IsLoaded", L"IsStarted", L"GetVersionString", L"BindAsLegacyV2Runtime",
    L"EnumerateInstalledRuntimes", L"EnumerateLoadedRuntimes",
    L"RequestRuntimeLoadedNotification",
    L"ConnectServer", L"ExecQuery", L"ExecQueryAsync",
    L"ExecNotificationQuery", L"ExecNotificationQueryAsync",
    L"ExecMethod", L"ExecMethodAsync", L"GetObject", L"DeleteInstance",
    L"PutInstance", L"AddRef", L"Release", L"QueryInterface",
    L"Next", L"Skip", L"Reset", L"Clone", L"BeginEnumeration",
    L"EndEnumeration", L"GetNames", L"GetPropertyQualifierSet",
    L"GetMethod", L"GetMethodQualifierSet", L"GetMethodOrigin",
    L"GetQualifierSet", L"PutMethod", L"Delete", L"DeleteMethod",
    L"GetObjectText", L"SpawnDerivedClass", L"SpawnInstance", L"CompareTo",
    L"GetPropertyOrigin", L"InheritsFrom", L"GetClass", L"GetInstances",
    L"GetInstancesAsync", L"GetReferences", L"GetReferencesAsync",
    L"GetFolder", L"GetTask", L"get_Xml", L"put_Xml",
    L"get_Name", L"put_Name", L"get_Path", L"put_Path",
    L"get_State", L"get_Enabled", L"put_Enabled",
    L"get_ApplicationName", L"put_ApplicationName",
    L"get_Action", L"put_Action", L"get_Direction", L"put_Direction",
    L"get_Profiles", L"put_Profiles", L"get_Rules",
    L"Add", L"Remove", L"Item", L"get__NewEnum", L"get_Count",
    L"load", L"store", L"exchange", L"compare_exchange_weak",
    L"compare_exchange_strong", L"fetch_add", L"fetch_sub",
    L"fetch_and", L"fetch_or", L"fetch_xor", L"is_lock_free",
    L"name", L"combine", L"global", L"classic",
    L"setw", L"setfill", L"setprecision", L"setbase", L"setiosflags",
    L"resetiosflags", L"fixed", L"scientific", L"hex", L"dec", L"oct",
    L"internal", L"showbase", L"noshowbase", L"showpoint", L"noshowpoint",
    L"showpos", L"noshowpos", L"uppercase", L"nouppercase",
    L"boolalpha", L"noboolalpha", L"unitbuf", L"nounitbuf",
    L"skipws", L"noskipws",
    L"S_OK", L"S_FALSE", L"E_FAIL", L"E_NOINTERFACE", L"E_POINTER",
    L"E_INVALIDARG", L"E_OUTOFMEMORY", L"E_UNEXPECTED", L"E_NOTIMPL",
    L"WBEM_S_NO_ERROR", L"WBEM_S_FALSE", L"WBEM_S_TIMEDOUT",
    L"WBEM_S_NO_MORE_DATA", L"WBEM_E_FAILED", L"WBEM_E_NOT_FOUND",
    L"first", L"second", L"value_type",
    L"size_type", L"difference_type", L"reference",
    L"pointer", L"iterator", L"const_iterator",
    L"make_pair", L"make_tuple", L"tie", L"forward", L"move",
    L"forward_as_tuple", L"tuple_cat", L"apply",
    L"invoke", L"invoke_result", L"decay", L"enable_if", L"conditional",
    L"integral_constant", L"bool_constant", L"is_same",
    L"is_convertible", L"remove_reference", L"remove_cv",
    L"add_pointer", L"add_reference", L"add_const"
};

static const set<wstring> CPP_RESERVED_FREE_FUNCTIONS = {
    L"GetMessage", L"GetMessageW", L"GetMessageA", L"PeekMessage",
    L"PeekMessageW", L"PeekMessageA", L"TranslateMessage", L"DispatchMessage",
    L"DispatchMessageW", L"DispatchMessageA", L"PostQuitMessage",
    L"PostMessage", L"PostMessageW", L"PostMessageA", L"SendMessage",
    L"SendMessageW", L"SendMessageA", L"DefWindowProc", L"DefWindowProcW",
    L"DefWindowProcA", L"RegisterClass", L"RegisterClassW", L"RegisterClassA",
    L"RegisterClassEx", L"RegisterClassExW", L"RegisterClassExA",
    L"CreateWindow", L"CreateWindowEx", L"CreateWindowExW", L"CreateWindowExA",
    L"ShowWindow", L"UpdateWindow", L"DestroyWindow", L"LoadIcon",
    L"LoadIconW", L"LoadIconA", L"LoadCursor", L"LoadCursorW", L"LoadCursorA",
    L"LoadString", L"LoadStringW", L"LoadStringA", L"MessageBox",
    L"MessageBoxW", L"MessageBoxA", L"GetWindowLongPtr", L"SetWindowLongPtr",
    L"GetWindowLong", L"SetWindowLong", L"SetTimer", L"KillTimer",
    L"InvalidateRect", L"GetClientRect", L"GetWindowRect",
    L"CreateFile", L"CreateFileW", L"CreateFileA", L"ReadFile", L"WriteFile",
    L"CloseHandle", L"DuplicateHandle", L"CreateThread", L"CreateProcess",
    L"CreateProcessW", L"CreateProcessA", L"OpenProcess", L"TerminateProcess",
    L"ExitProcess", L"ExitThread", L"WaitForSingleObject",
    L"WaitForMultipleObjects", L"GetExitCodeProcess", L"GetExitCodeThread",
    L"GetCurrentProcess", L"GetCurrentThread", L"GetCurrentProcessId",
    L"GetCurrentThreadId", L"Sleep", L"SleepEx", L"GetLastError",
    L"SetLastError", L"FormatMessage", L"FormatMessageW", L"FormatMessageA",
    L"LoadLibrary", L"LoadLibraryW", L"LoadLibraryA", L"LoadLibraryEx",
    L"GetProcAddress", L"FreeLibrary", L"GetModuleHandle",
    L"GetModuleHandleW", L"GetModuleHandleA", L"GetModuleFileName",
    L"GetModuleFileNameW", L"GetModuleFileNameA",
    L"VirtualAlloc", L"VirtualFree", L"VirtualProtect", L"HeapAlloc",
    L"HeapFree", L"HeapCreate", L"HeapDestroy", L"GlobalAlloc", L"GlobalFree",
    L"LocalAlloc", L"LocalFree",
    L"RegOpenKeyEx", L"RegOpenKeyExW", L"RegOpenKeyExA", L"RegCloseKey",
    L"RegQueryValueEx", L"RegQueryValueExW", L"RegQueryValueExA",
    L"RegSetValueEx", L"RegSetValueExW", L"RegSetValueExA", L"RegCreateKeyEx",
    L"RegCreateKeyExW", L"RegCreateKeyExA", L"RegDeleteKey", L"RegDeleteValue",
    L"RegEnumKeyEx", L"RegEnumValue",
    L"CoInitialize", L"CoInitializeEx", L"CoUninitialize", L"CoCreateInstance",
    L"CoCreateInstanceEx", L"CLSIDFromString", L"IIDFromString",
    L"VariantInit", L"VariantClear", L"SysAllocString", L"SysFreeString",
    L"malloc", L"calloc", L"realloc", L"free", L"memcpy", L"memmove",
    L"memset", L"memcmp", L"strlen", L"strcpy", L"strcpy_s", L"strcat",
    L"strcat_s", L"strcmp", L"strncmp", L"sprintf", L"sprintf_s", L"snprintf",
    L"vsnprintf", L"printf", L"fprintf", L"wprintf", L"wcslen", L"wcscpy",
    L"wcscpy_s", L"wcscat", L"wcscat_s", L"wcscmp", L"wcsncmp"
};

static const set<wstring> CSHARP_STMT_WORDS = {
    L"return", L"throw", L"new", L"else", L"do", L"goto", L"case", L"yield",
    L"await", L"lock", L"using", L"namespace", L"checked", L"unchecked",
    L"fixed", L"default", L"switch", L"foreach", L"for", L"while", L"if",
    L"catch", L"finally", L"try", L"delegate", L"event", L"operator"
};

static const set<wstring> CPP_STMT_WORDS = {
    L"return", L"throw", L"new", L"delete", L"else", L"do", L"goto", L"case",
    L"typedef", L"using", L"namespace", L"template", L"friend", L"sizeof",
    L"co_return", L"co_yield", L"co_await", L"static_assert", L"operator",
    L"switch", L"for", L"while", L"if", L"catch", L"try", L"default"
};

static const set<wstring> CSHARP_MODIFIER_WORDS = {
    L"public", L"private", L"protected", L"internal", L"static", L"sealed",
    L"abstract", L"partial", L"virtual", L"override", L"async", L"unsafe",
    L"extern", L"new", L"readonly", L"const", L"volatile", L"event",
    L"delegate", L"explicit", L"implicit"
};

static const set<wstring> CPP_MODIFIER_WORDS = {
    L"explicit", L"static", L"virtual", L"inline", L"friend", L"constexpr",
    L"mutable", L"extern", L"public", L"private", L"protected"
};

static bool isStatementWord(const wstring& name, Lang lang) {
    if (lang == Lang::CSharp) return CSHARP_STMT_WORDS.count(name) != 0;
    if (lang == Lang::Cpp) return CPP_STMT_WORDS.count(name) != 0;
    return false;
}

static bool isModifierOnlyWord(const wstring& name, Lang lang) {
    if (lang == Lang::CSharp) return CSHARP_MODIFIER_WORDS.count(name) != 0;
    if (lang == Lang::Cpp) return CPP_MODIFIER_WORDS.count(name) != 0;
    return false;
}

// Names supplied by System.Object are available on every C# object and must
// never be treated as project-owned methods by the name-based renamer.
// External AsmResolver/BitMono dependency symbols used by the supplied project.
// These are API contracts, not declarations owned by the source being obfuscated.
// Keep them out of name discovery and member rewriting even if another project
// happens to declare an identifier with the same spelling.
static const set<wstring> CSHARP_EXTERNAL_TYPES = {
    L"ModuleDefinition", L"TypeDefinition", L"MethodDefinition",
    L"MethodSignature", L"GenericContext", L"ITypeDefOrRef",
    L"GenericInstanceTypeSignature", L"SignatureComparer", L"Utf8String",
    L"ModuleReaderParameters", L"IPEImageBuilder", L"ReferenceImporter",
    L"IAssemblyResolver", L"MethodImplementation", L"TypeSpecification",
    L"TypeSignature", L"AssemblyDefinition", L"AssemblyReference",
    L"CorLibTypeSignature", L"FieldDefinition", L"PropertyDefinition",
    L"EventDefinition", L"ParameterDefinition", L"CustomAttribute"
};

static const set<wstring> CSHARP_EXTERNAL_MEMBERS = {
    // AsmResolver metadata model members used through external dependency types.
    // A same-spelled project declaration must not cause these API accesses to
    // be rewritten (e.g. TypeSpecification.Signature or TypeDefinition.Methods).
    L"ThrowIfCancellationRequested", L"GetAllTypes", L"ResolveOrNull",
    L"InstantiateGenericTypes", L"Signature", L"Methods", L"BaseType",
    L"IsVirtual"
};

static const set<wstring> CSHARP_OBJECT_MEMBERS = {
    L"ReferenceEquals", L"Equals", L"GetHashCode", L"ToString",
    L"GetType", L"MemberwiseClone", L"Finalize"
};

static bool isCSharpRuntimeSpecialName(const wstring& name) {
    if (CSHARP_OBJECT_MEMBERS.count(name)) return true;
    // CLR/compiler special-name methods are contracts, not ordinary identifiers.
    static const wchar_t* prefixes[] = { L"get_", L"set_", L"add_", L"remove_", L"raise_", L"op_" };
    for (const wchar_t* prefix : prefixes) {
        const size_t n = wcslen(prefix);
        if (name.size() > n && name.compare(0, n, prefix) == 0) return true;
    }
    return false;
}

static bool isReserved(const wstring& name, Lang lang) {
    switch (lang) {
    case Lang::VB:
        return VB_KEYWORDS.count(name) != 0 || DOTNET_TYPES.count(name) != 0;
    case Lang::CSharp:
        return CSHARP_KEYWORDS.count(name) != 0 || DOTNET_TYPES.count(name) != 0 ||
            CSHARP_EXTERNAL_TYPES.count(name) != 0 || isCSharpRuntimeSpecialName(name);
    case Lang::Cpp:
        return CPP_KEYWORDS.count(name) != 0 || CPP_STD_TYPES.count(name) != 0;
    }
    return true;
}

// ============================================================================
// STRING UTILS
// ============================================================================
static wstring toLowerW(const wstring& s) {
    wstring r = s;
    transform(r.begin(), r.end(), r.begin(), ::towlower);
    return r;
}

static bool iequals(const wstring& a, const wstring& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++)
        if (towlower(a[i]) != towlower(b[i])) return false;
    return true;
}

static string wstringToString(const wstring& ws) {
    string out;
    out.reserve(ws.size() * 2);
    for (size_t i = 0; i < ws.size(); i++) {
        unsigned long cp = (unsigned long)(wchar_t)ws[i];
        if (sizeof(wchar_t) == 2 && cp >= 0xD800 && cp <= 0xDBFF && i + 1 < ws.size()) {
            unsigned long lo = (unsigned long)(wchar_t)ws[i + 1];
            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                i++;
            }
        }
        if (cp <= 0x7F) out += (char)cp;
        else if (cp <= 0x7FF) {
            out += (char)(0xC0 | (cp >> 6));
            out += (char)(0x80 | (cp & 0x3F));
        }
        else if (cp <= 0xFFFF) {
            out += (char)(0xE0 | (cp >> 12));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        }
        else {
            out += (char)(0xF0 | (cp >> 18));
            out += (char)(0x80 | ((cp >> 12) & 0x3F));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        }
    }
    return out;
}

static wstring stringToWstring(const string& s) {
    wstring out;
    out.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = (unsigned char)s[i];
        unsigned long cp = 0;
        int extra = 0;
        if (c < 0x80) { cp = c; extra = 0; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
        else { i++; continue; }
        if (i + extra >= s.size()) break;
        bool ok = true;
        for (int k = 1; k <= extra; k++) {
            unsigned char cc = (unsigned char)s[i + k];
            if ((cc & 0xC0) != 0x80) { ok = false; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (!ok) { i++; continue; }
        i += extra + 1;
        if (sizeof(wchar_t) == 2 && cp > 0xFFFF) {
            cp -= 0x10000;
            out += (wchar_t)(0xD800 + (cp >> 10));
            out += (wchar_t)(0xDC00 + (cp & 0x3FF));
        }
        else out += (wchar_t)cp;
    }
    return out;
}

static wstring trimW(const wstring& s) {
    wstring r = s;
    size_t a = r.find_first_not_of(L" \t\r\n");
    if (a == wstring::npos) return L"";
    size_t b = r.find_last_not_of(L" \t\r\n");
    return r.substr(a, b - a + 1);
}

static wstring firstWordOf(const wstring& s) {
    size_t i = 0;
    while (i < s.size() && iswspace(s[i])) i++;
    size_t start = i;
    while (i < s.size() && (iswalnum(s[i]) || s[i] == L'_')) i++;
    return s.substr(start, i - start);
}

void LogMessage(const wchar_t* msg, COLORREF color);
void LogMessage(const wstring& msg, COLORREF color);

// ============================================================================
// SYMBOL STATE
// ============================================================================
static set<wstring> g_generatedWin32Symbols;
static set<wstring> g_generatedThirdPartySymbols;
static set<wstring> g_generatedHeaderOnlySymbols;
static set<wstring> g_generatedNetSymbols;

static std::atomic<int> g_hitMembers{ 0 };
static std::atomic<int> g_hitFreeFn{ 0 };
static std::atomic<int> g_hitWin32{ 0 };
static std::atomic<int> g_hitThirdParty{ 0 };
static std::atomic<int> g_hitHeaderOnly{ 0 };
static std::atomic<int> g_hitNet{ 0 };
static std::atomic<int> g_hitMiss{ 0 };
static std::atomic<int> g_totalLookups{ 0 };

static void resetLayerHits() {
    g_hitMembers = 0; g_hitFreeFn = 0; g_hitWin32 = 0; g_hitThirdParty = 0;
    g_hitHeaderOnly = 0; g_hitNet = 0; g_hitMiss = 0; g_totalLookups = 0;
}

static bool isWin32MacroConstant(const wstring& name) {
    static const wchar_t* kPrefixes[] = {
        L"WM_", L"WS_", L"CS_", L"SW_", L"BS_", L"ES_", L"SS_", L"IDC_", L"IDI_",
        L"GWL_", L"GWLP_", L"CW_", L"PS_", L"DT_", L"MF_", L"BM_", L"SM_", L"VK_",
        L"TPM_", L"LWA_", L"WS_EX_", L"HWND_", L"COLOR_", L"SWP_", L"LB_", L"CB_",
        L"EM_", L"TVM_", L"TVS_", L"LVS_", L"LVM_", L"ODS_", L"DFC_", L"DFCS_"
    };
    if (name.size() < 3) return false;
    for (auto* p : kPrefixes) {
        size_t plen = wcslen(p);
        if (name.compare(0, plen, p) == 0) {
            bool allCapsTail = true;
            for (size_t i = plen; i < name.size(); i++) {
                wchar_t c = name[i];
                if (!(iswupper(c) || iswdigit(c) || c == L'_')) { allCapsTail = false; break; }
            }
            if (allCapsTail) return true;
        }
    }
    return false;
}

static bool isFrameworkMember(const wstring& name) {
    g_totalLookups++;
    if (CSHARP_EXTERNAL_MEMBERS.count(name)) { g_hitNet++; return true; }
    if (isWin32MacroConstant(name)) { g_hitWin32++; return true; }
    if (CPP_RESERVED_MEMBERS.count(name)) { g_hitMembers++; return true; }
    if (CPP_RESERVED_FREE_FUNCTIONS.count(name)) { g_hitFreeFn++; return true; }
    if (g_generatedWin32Symbols.count(name)) { g_hitWin32++; return true; }
    if (g_generatedThirdPartySymbols.count(name)) { g_hitThirdParty++; return true; }
    if (g_generatedHeaderOnlySymbols.count(name)) { g_hitHeaderOnly++; return true; }
    if (g_generatedNetSymbols.count(name)) { g_hitNet++; return true; }
    g_hitMiss++;
    return false;
}

// ============================================================================
// NAME GENERATOR
// ============================================================================
static const BYTE CRYPTO_KEY[32] = {
    0x2E, 0xBE, 0x5C, 0xCD, 0x94, 0x6C, 0xB2, 0xB5,
    0x78, 0x3A, 0x20, 0x26, 0x49, 0x87, 0x5F, 0x26,
    0x23, 0xB8, 0x59, 0x1E, 0xCF, 0x9D, 0x27, 0x0A,
    0xE3, 0x92, 0x1C, 0x89, 0x45, 0x25, 0x26, 0x09
};

static const BYTE CRYPTO_IV[16] = {
    0xAD, 0xFB, 0x58, 0x5A, 0xEB, 0x1C, 0x42, 0x23,
    0xE2, 0x34, 0x8E, 0x3D, 0x6C, 0x61, 0xA8, 0x9D
};

static vector<uint8_t> AddPKCS7Padding(const vector<uint8_t>& data) {
    size_t padLen = 16 - (data.size() % 16);
    if (padLen == 0) padLen = 16;
    vector<uint8_t> padded = data;
    padded.resize(data.size() + padLen, static_cast<uint8_t>(padLen));
    return padded;
}

static string Base64EncodeBytes(const vector<uint8_t>& data) {
    static const char* b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    string result;
    size_t i = 0;
    unsigned char a3[3], a4[4];
    for (size_t idx = 0; idx < data.size(); idx++) {
        a3[i++] = data[idx];
        if (i == 3) {
            a4[0] = (a3[0] & 0xfc) >> 2;
            a4[1] = ((a3[0] & 0x03) << 4) + ((a3[1] & 0xf0) >> 4);
            a4[2] = ((a3[1] & 0x0f) << 2) + ((a3[2] & 0xc0) >> 6);
            a4[3] = a3[2] & 0x3f;
            for (i = 0; i < 4; i++) result += b64[a4[i]];
            i = 0;
        }
    }
    if (i) {
        for (size_t j = i; j < 3; j++) a3[j] = 0;
        a4[0] = (a3[0] & 0xfc) >> 2;
        a4[1] = ((a3[0] & 0x03) << 4) + ((a3[1] & 0xf0) >> 4);
        a4[2] = ((a3[1] & 0x0f) << 2) + ((a3[2] & 0xc0) >> 6);
        for (size_t j = 0; j < i + 1; j++) result += b64[a4[j]];
        while (i++ < 3) result += '=';
    }
    return result;
}

class CryptoProvider {
    HCRYPTPROV hProv = NULL;
    HCRYPTKEY hKey = NULL;

    void InitCrypto() {
        if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
            throw runtime_error("Failed to acquire crypto context");
        struct { BLOBHEADER header; DWORD keySize; BYTE keyBytes[32]; } keyBlob;
        keyBlob.header.bType = PLAINTEXTKEYBLOB;
        keyBlob.header.bVersion = CUR_BLOB_VERSION;
        keyBlob.header.reserved = 0;
        keyBlob.header.aiKeyAlg = CALG_AES_256;
        keyBlob.keySize = 32;
        memcpy(keyBlob.keyBytes, CRYPTO_KEY, 32);
        if (!CryptImportKey(hProv, (BYTE*)&keyBlob, sizeof(keyBlob), 0, 0, &hKey)) {
            CryptReleaseContext(hProv, 0);
            throw runtime_error("Failed to import key");
        }
        DWORD mode = CRYPT_MODE_ECB;
        if (!CryptSetKeyParam(hKey, KP_MODE, (BYTE*)&mode, 0)) {
            CryptDestroyKey(hKey); CryptReleaseContext(hProv, 0);
            throw runtime_error("Failed to set ECB mode");
        }
    }

public:
    CryptoProvider() { InitCrypto(); }
    ~CryptoProvider() {
        if (hKey) CryptDestroyKey(hKey);
        if (hProv) CryptReleaseContext(hProv, 0);
    }

    void EncryptBlock(const BYTE* input, BYTE* output) {
        DWORD dataLen = 16;
        BYTE temp[16];
        memcpy(temp, input, 16);
        if (!CryptEncrypt(hKey, 0, FALSE, 0, temp, &dataLen, 16))
            throw runtime_error("Block encryption failed");
        memcpy(output, temp, 16);
    }

    vector<uint8_t> CFB8_Encrypt(const vector<uint8_t>& plaintext, const BYTE* iv) {
        vector<uint8_t> ciphertext; ciphertext.reserve(plaintext.size());
        BYTE feedback[16]; memcpy(feedback, iv, 16);
        for (size_t i = 0; i < plaintext.size(); i++) {
            BYTE encFeedback[16];
            EncryptBlock(feedback, encFeedback);
            BYTE cipherByte = plaintext[i] ^ encFeedback[0];
            ciphertext.push_back(cipherByte);
            memmove(feedback, feedback + 1, 15);
            feedback[15] = cipherByte;
        }
        return ciphertext;
    }
};

enum class ObfuscationCharset { O0o, vwv, I1lL };

class GlobalNameGenerator {
    map<wstring, wstring, less<>> nameMap;
    set<wstring> usedNamesLower;
    int counter = 0;
    uint32_t freshSeedCounter = 0xA5A5A5A5u;
    ObfuscationCharset charset = ObfuscationCharset::O0o;

    static uint32_t fnv1a(const wstring& s) {
        uint32_t h = 2166136261u;
        for (wchar_t c : s) { h ^= (uint32_t)c; h *= 16777619u; }
        return h;
    }

    static wchar_t firstCharForAlt(ObfuscationCharset cs, mt19937& rng) {
        if (cs == ObfuscationCharset::vwv) return (rng() % 2 == 0) ? L'v' : L'w';
        int c = rng() % 3;
        if (c == 0) return L'I';
        if (c == 1) return L'l';
        return L'L';
    }

    static wchar_t randCharForAlt(ObfuscationCharset cs, mt19937& rng) {
        if (cs == ObfuscationCharset::vwv) return (rng() % 2 == 0) ? L'v' : L'w';
        int c = rng() % 4;
        if (c == 0) return L'I';
        if (c == 1) return L'l';
        if (c == 2) return L'L';
        return L'1';
    }

    wstring makeNameForSeed(uint32_t seed) const {
        mt19937 localRng(seed);
        uniform_int_distribution<int> lenDist(MIN_NAME_LEN, MAX_NAME_LEN);
        int len = lenDist(localRng);
        if (charset == ObfuscationCharset::O0o) {
            uniform_int_distribution<int> charDist(0, 3);
            wstring name = L"o";
            for (int i = 1; i < len; i++) {
                int c = charDist(localRng);
                switch (c) {
                case 0: name += L'O'; break;
                case 1: name += L'o'; break;
                case 2: name += L'0'; break;
                case 3: name += L'O'; break;
                }
            }
            return name;
        }
        wstring name;
        name += firstCharForAlt(charset, localRng);
        for (int i = 1; i < len; i++) name += randCharForAlt(charset, localRng);
        return name;
    }

public:
    GlobalNameGenerator() = default;
    void setCharset(ObfuscationCharset cs) { charset = cs; }
    void reset() {
        nameMap.clear();
        usedNamesLower.clear();
        counter = 0;
        freshSeedCounter = 0xA5A5A5A5u;
    }

    // Seed this file's generator with the solution-wide canonical assignment.
    // This keeps the same source identifier mapped identically in every project/file.
    void rememberName(const wstring& original, const wstring& obfuscated) {
        auto it = nameMap.find(original);
        if (it != nameMap.end()) return;
        nameMap[original] = obfuscated;
        usedNamesLower.insert(toLowerW(obfuscated));
    }

    wstring generateName(const wstring& original) {
        uint32_t seed = fnv1a(original);
        wstring name = makeNameForSeed(seed);
        wstring lowerName = toLowerW(name);
        if (usedNamesLower.count(lowerName)) {
            wstring uniqueName = name + to_wstring(counter++);
            wstring uniqueLower = toLowerW(uniqueName);
            while (usedNamesLower.count(uniqueLower)) {
                uniqueName = name + to_wstring(counter++);
                uniqueLower = toLowerW(uniqueName);
            }
            name = uniqueName;
            lowerName = uniqueLower;
        }
        usedNamesLower.insert(lowerName);
        return name;
    }

    wstring generateFreshName() {
        freshSeedCounter = freshSeedCounter * 1103515245u + 12345u;
        wstring name = makeNameForSeed(freshSeedCounter);
        wstring lowerName = toLowerW(name);
        while (usedNamesLower.count(lowerName)) {
            wstring uniqueName = name + to_wstring(counter++);
            lowerName = toLowerW(uniqueName);
            name = uniqueName;
        }
        usedNamesLower.insert(lowerName);
        return name;
    }

    wstring getObfuscatedName(const wstring& original) {
        auto it = nameMap.find(original);
        if (it != nameMap.end()) return it->second;
        wstring obf = generateName(original);
        nameMap[original] = obf;
        return obf;
    }
};

// Standalone files keep their original independent naming behavior. A selected
// solution temporarily switches every per-file engine to one shared generator.
static GlobalNameGenerator g_defaultNameGenerator;
static GlobalNameGenerator g_solutionNameGenerator;
static GlobalNameGenerator* g_activeNameGenerator = &g_defaultNameGenerator;

static wstring UnescapeCFamilyString(const wstring& raw) {
    wstring out; out.reserve(raw.size());
    size_t i = 0;
    while (i < raw.size()) {
        if (raw[i] == L'\\' && i + 1 < raw.size()) {
            wchar_t n = raw[i + 1];
            switch (n) {
            case L'n': out += L'\r\n'; i += 2; break;
            case L't': out += L'\t'; i += 2; break;
            case L'r': out += L'\r'; i += 2; break;
            case L'0': out += L'\0'; i += 2; break;
            case L'a': out += L'\a'; i += 2; break;
            case L'b': out += L'\b'; i += 2; break;
            case L'f': out += L'\f'; i += 2; break;
            case L'v': out += L'\v'; i += 2; break;
            case L'\\': out += L'\\'; i += 2; break;
            case L'"': out += L'"'; i += 2; break;
            case L'\'': out += L'\''; i += 2; break;
            case L'u': {
                unsigned long cp = 0; int consumed = 0;
                for (int k = 0; k < 4 && i + 2 + k < raw.size() && iswxdigit(raw[i + 2 + k]); k++) {
                    wchar_t h = raw[i + 2 + k];
                    int v = iswdigit(h) ? (h - L'0') : (towlower(h) - L'a' + 10);
                    cp = (cp << 4) | (unsigned long)v;
                    consumed++;
                }
                if (consumed == 4) { out += (wchar_t)cp; i += 2 + 4; }
                else { out += L'\\'; out += L'u'; i += 2; }
                break;
            }
            case L'U': {
                unsigned long cp = 0; int consumed = 0;
                for (int k = 0; k < 8 && i + 2 + k < raw.size() && iswxdigit(raw[i + 2 + k]); k++) {
                    wchar_t h = raw[i + 2 + k];
                    int v = iswdigit(h) ? (h - L'0') : (towlower(h) - L'a' + 10);
                    cp = (cp << 4) | (unsigned long)v;
                    consumed++;
                }
                if (consumed == 8) {
                    if (cp <= 0xFFFF) {
                        out += (wchar_t)cp;
                    }
                    else {
                        unsigned long v = cp - 0x10000;
                        out += (wchar_t)(0xD800 + (v >> 10));
                        out += (wchar_t)(0xDC00 + (v & 0x3FF));
                    }
                    i += 2 + 8;
                }
                else { out += L'\\'; out += L'U'; i += 2; }
                break;
            }
            case L'x': {
                unsigned long cp = 0; int consumed = 0;
                for (int k = 0; k < 8 && i + 2 + k < raw.size() && iswxdigit(raw[i + 2 + k]); k++) {
                    wchar_t h = raw[i + 2 + k];
                    int v = iswdigit(h) ? (h - L'0') : (towlower(h) - L'a' + 10);
                    cp = (cp << 4) | (unsigned long)v;
                    consumed++;
                }
                if (consumed > 0) { out += (wchar_t)cp; i += 2 + consumed; }
                else { out += L'\\'; out += L'x'; i += 2; }
                break;
            }
            default:
                out += L'\\';
                out += n;
                i += 2;
                break;
            }
        }
        else { out += raw[i]; i++; }
    }
    return out;
}

static int BraceDelta(const wstring& line, bool& inBlockComment) {
    int delta = 0;
    size_t i = 0, n = line.size();
    while (i < n) {
        if (inBlockComment) {
            if (line[i] == L'*' && i + 1 < n && line[i + 1] == L'/') { inBlockComment = false; i += 2; }
            else i++;
            continue;
        }
        wchar_t c = line[i];
        if (c == L'/' && i + 1 < n && line[i + 1] == L'/') break;
        if (c == L'/' && i + 1 < n && line[i + 1] == L'*') { inBlockComment = true; i += 2; continue; }
        if (c == L'"') {
            i++;
            while (i < n && line[i] != L'"') { if (line[i] == L'\\' && i + 1 < n) i += 2; else i++; }
            if (i < n) i++;
            continue;
        }
        if (c == L'\'') {
            i++;
            while (i < n && line[i] != L'\'') { if (line[i] == L'\\' && i + 1 < n) i += 2; else i++; }
            if (i < n) i++;
            continue;
        }
        if (c == L'{') { delta++; i++; continue; }
        if (c == L'}') { delta--; i++; continue; }
        i++;
    }
    return delta;
}

static size_t FindMatchingBrace(const wstring& text, size_t openBracePos) {
    int depth = 1;
    size_t i = openBracePos + 1, n = text.size();
    while (i < n) {
        wchar_t c = text[i];
        if (c == L'/' && i + 1 < n && text[i + 1] == L'/') {
            i += 2;
            while (i < n && text[i] != L'\r\n') i++;
            continue;
        }
        if (c == L'/' && i + 1 < n && text[i + 1] == L'*') {
            i += 2;
            while (i + 1 < n && !(text[i] == L'*' && text[i + 1] == L'/')) i++;
            i = (i + 1 < n) ? i + 2 : n;
            continue;
        }
        if (c == L'"') {
            i++;
            while (i < n && text[i] != L'"') { if (text[i] == L'\\' && i + 1 < n) i += 2; else i++; }
            if (i < n) i++;
            continue;
        }
        if (c == L'\'') {
            i++;
            while (i < n && text[i] != L'\'') { if (text[i] == L'\\' && i + 1 < n) i += 2; else i++; }
            if (i < n) i++;
            continue;
        }
        if (c == L'{') { depth++; i++; continue; }
        if (c == L'}') { depth--; if (depth == 0) return i; i++; continue; }
        i++;
    }
    return wstring::npos;
}

class StringEncryptionHelper {
    GlobalNameGenerator* ng;
    CryptoProvider crypto;

public:
    explicit StringEncryptionHelper(GlobalNameGenerator* nameGen) : ng(nameGen) {}
    wstring generateVarName() { return ng->generateFreshName(); }

    string encryptString(const string& plain) {
        if (plain.empty()) return "";
        vector<uint8_t> plainBytes(plain.begin(), plain.end());
        vector<uint8_t> padded = AddPKCS7Padding(plainBytes);
        vector<uint8_t> encrypted = crypto.CFB8_Encrypt(padded, CRYPTO_IV);
        return Base64EncodeBytes(encrypted);
    }

    wstring encryptStringW(const wstring& plain) {
        return stringToWstring(encryptString(wstringToString(plain)));
    }

    struct StubResult { vector<wstring> lines; wstring finalVar; };

    StubResult generateDecryptStub(const wstring& encryptedB64, Lang lang = Lang::VB) {
        StubResult res;
        wstring v1 = generateVarName();
        wstring v2 = generateVarName();
        switch (lang) {
        case Lang::CSharp:
            res.lines.push_back(L"string " + v1 + L" = \"" + encryptedB64 + L"\";");
            res.lines.push_back(L"string " + v2 + L" = mxcncbs.ertrymn(" + v1 + L");");
            break;
        case Lang::Cpp:
            res.lines.push_back(L"std::string " + v1 + L" = \"" + encryptedB64 + L"\";");
            res.lines.push_back(L"std::string " + v2 + L" = mxcncbs::ertrymn(" + v1 + L");");
            break;
        default:
            res.lines.push_back(L"Dim " + v1 + L" As String = \"" + encryptedB64 + L"\"");
            res.lines.push_back(L"Dim " + v2 + L" As String = mxcncbs.ertrymn(" + v1 + L")");
            break;
        }
        res.finalVar = v2;
        return res;
    }
};

class DeadCodeGenerator {
    mt19937 rng;
    GlobalNameGenerator* ng;

    wstring generateRandomString(int len) {
        uniform_int_distribution<int> charDist(0, 61);
        const wchar_t chars[] = L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        wstring result;
        for (int i = 0; i < len; i++) result += chars[charDist(rng)];
        return result;
    }

public:
    explicit DeadCodeGenerator(GlobalNameGenerator* nameGen) : ng(nameGen) { rng.seed((unsigned)time(nullptr) ^ clock() ^ 0xDEAD); }

    wstring generateJunkFunction() {
        wstring funcName = ng->generateFreshName();
        wstring var1 = ng->generateFreshName(), var2 = ng->generateFreshName(), var3 = ng->generateFreshName(), var4 = ng->generateFreshName();
        uniform_int_distribution<int> typeDist(0, 5);
        int type = typeDist(rng);
        wstringstream ss;
        ss << L"    Private Function " << funcName << L"() As Integer\r\n";
        switch (type) {
        case 0:
            ss << L"        Dim " << var1 << L" As Integer = " << (rng() % 900 + 100) << L"\r\n"
                << L"        Dim " << var2 << L" As Integer = " << (rng() % 900 + 100) << L"\r\n"
                << L"        Dim " << var3 << L" As Integer = " << var1 << L" + " << var2 << L"\r\n"
                << L"        Dim " << var4 << L" As Integer = " << var3 << L" * " << (rng() % 10 + 2) << L"\r\n"
                << L"        If " << var4 << L" < 0 Then\r\n            Return -1\r\n"
                << L"        ElseIf " << var4 << L" > 999999 Then\r\n            Return 1\r\n        End If\r\n"
                << L"        Return " << var4 << L" Mod 7\r\n";
            break;
        case 1:
            ss << L"        Dim " << var1 << L" As String = \"" << generateRandomString(8) << L"\"\r\n"
                << L"        Dim " << var2 << L" As String = \"" << generateRandomString(8) << L"\"\r\n"
                << L"        Dim " << var3 << L" As Integer = " << var1 << L".Length + " << var2 << L".Length\r\n"
                << L"        Dim " << var4 << L" As String = " << var1 << L" & " << var2 << L"\r\n"
                << L"        If " << var3 << L" > 50 Then\r\n            Return " << var3 << L" * 2\r\n        End If\r\n"
                << L"        Return " << var4 << L".GetHashCode() Mod 100\r\n";
            break;
        case 2:
            ss << L"        Dim " << var1 << L"(" << (rng() % 10 + 5) << L") As Integer\r\n"
                << L"        Dim " << var2 << L" As Integer = 0\r\n"
                << L"        For " << var3 << L" As Integer = 0 To " << var1 << L".Length - 1\r\n"
                << L"            " << var1 << L"(" << var3 << L") = (" << var3 << L" * " << (rng() % 7 + 3) << L") Mod 256\r\n"
                << L"            " << var2 << L" += " << var1 << L"(" << var3 << L")\r\n        Next\r\n"
                << L"        If " << var2 << L" > 1000 Then\r\n            Return " << var2 << L" \\ 10\r\n        End If\r\n"
                << L"        Return " << var2 << L" Mod 13\r\n";
            break;
        case 3:
            ss << L"        Dim " << var1 << L" As Integer = 0\r\n"
                << L"        For " << var2 << L" As Integer = 1 To " << (rng() % 5 + 3) << L"\r\n"
                << L"            For " << var3 << L" As Integer = 1 To " << (rng() % 5 + 3) << L"\r\n"
                << L"                " << var1 << L" += " << var2 << L" * " << var3 << L"\r\n"
                << L"                If " << var1 << L" > 500 Then\r\n                    Exit For\r\n                End If\r\n"
                << L"            Next\r\n            If " << var1 << L" > 500 Then\r\n                Exit For\r\n            End If\r\n"
                << L"        Next\r\n        Return " << var1 << L" Mod 17\r\n";
            break;
        case 4:
            ss << L"        Dim " << var1 << L" As Integer = " << (rng() % 20 + 1) << L"\r\n"
                << L"        Dim " << var2 << L" As Integer = 0\r\n"
                << L"        Select Case " << var1 << L"\r\n"
                << L"            Case 1 To 5\r\n                " << var2 << L" = " << var1 << L" * 3\r\n"
                << L"            Case 6 To 10\r\n                " << var2 << L" = " << var1 << L" * 5\r\n"
                << L"            Case 11 To 15\r\n                " << var2 << L" = " << var1 << L" * 7\r\n"
                << L"            Case Else\r\n                " << var2 << L" = " << var1 << L" * 11\r\n"
                << L"        End Select\r\n        Return " << var2 << L" Mod 23\r\n";
            break;
        case 5:
            ss << L"        Dim " << var1 << L" As Integer = " << (rng() % 100 + 1) << L"\r\n"
                << L"        Dim " << var2 << L" As Integer = 0\r\n"
                << L"        Try\r\n            " << var2 << L" = " << var1 << L" * " << (rng() % 10 + 2) << L"\r\n"
                << L"            If " << var2 << L" < 0 Then\r\n                Throw New InvalidOperationException()\r\n            End If\r\n"
                << L"        Catch ex As Exception\r\n            " << var2 << L" = -1\r\n        End Try\r\n"
                << L"        Return " << var2 << L" Mod 31\r\n";
            break;
        }
        ss << L"    End Function\r\n";
        return ss.str();
    }

    wstring generateJunkSub() {
        wstring subName = ng->generateFreshName();
        wstring var1 = ng->generateFreshName(), var2 = ng->generateFreshName(), var3 = ng->generateFreshName(), var4 = ng->generateFreshName();
        uniform_int_distribution<int> typeDist(0, 4);
        int type = typeDist(rng);
        wstringstream ss;
        ss << L"    Private Sub " << subName << L"()\r\n";
        switch (type) {
        case 0:
            ss << L"        Dim " << var1 << L" As DateTime = DateTime.Now\r\n"
                << L"        Dim " << var2 << L" As TimeSpan = TimeSpan.FromSeconds(" << (rng() % 3600 + 1) << L")\r\n"
                << L"        Dim " << var3 << L" As DateTime = " << var1 << L" + " << var2 << L"\r\n"
                << L"        If " << var3 << L" > " << var1 << L" Then\r\n"
                << L"            Dim " << var4 << L" As Integer = " << var3 << L".Second + " << var1 << L".Minute\r\n        End If\r\n";
            break;
        case 1:
            ss << L"        Dim " << var1 << L" As New System.Text.StringBuilder()\r\n"
                << L"        " << var1 << L".Append(\"" << generateRandomString(12) << L"\")\r\n"
                << L"        " << var1 << L".Append(\"" << generateRandomString(8) << L"\")\r\n"
                << L"        Dim " << var2 << L" As String = " << var1 << L".ToString()\r\n"
                << L"        If " << var2 << L".Length > 10 Then\r\n            " << var1 << L".Clear()\r\n        End If\r\n";
            break;
        case 2:
            ss << L"        Dim " << var1 << L" As New Dictionary(Of String, Integer)\r\n"
                << L"        " << var1 << L".Add(\"" << generateRandomString(5) << L"\", " << (rng() % 100) << L")\r\n"
                << L"        " << var1 << L".Add(\"" << generateRandomString(5) << L"\", " << (rng() % 100) << L")\r\n"
                << L"        Dim " << var2 << L" As Integer = 0\r\n"
                << L"        For Each " << var3 << L" As KeyValuePair(Of String, Integer) In " << var1 << L"\r\n"
                << L"            " << var2 << L" += " << var3 << L".Value\r\n        Next\r\n";
            break;
        case 3:
            ss << L"        Dim " << var1 << L" As New List(Of Integer)\r\n"
                << L"        For " << var2 << L" As Integer = 1 To " << (rng() % 8 + 3) << L"\r\n"
                << L"            " << var1 << L".Add(" << var2 << L" * " << (rng() % 5 + 2) << L")\r\n        Next\r\n"
                << L"        " << var1 << L".Sort()\r\n        " << var1 << L".Reverse()\r\n"
                << L"        Dim " << var3 << L" As Integer = " << var1 << L".Count\r\n";
            break;
        case 4:
            ss << L"        Dim " << var1 << L" As Double = " << (rng() % 100 + 1) << L"." << (rng() % 99 + 1) << L"\r\n"
                << L"        Dim " << var2 << L" As Double = Math.Sqrt(" << var1 << L")\r\n"
                << L"        Dim " << var3 << L" As Double = Math.Pow(" << var2 << L", 2)\r\n"
                << L"        If Math.Abs(" << var3 << L" - " << var1 << L") < 0.001 Then\r\n"
                << L"            Dim " << var4 << L" As Double = " << var1 << L" * " << var2 << L"\r\n"
                << L"        Else\r\n            Dim " << var4 << L" As Double = " << var1 << L" + " << var2 << L"\r\n        End If\r\n";
            break;
        }
        ss << L"    End Sub\r\n";
        return ss.str();
    }

    wstring generateJunkFunctionCS() {
        wstring funcName = ng->generateFreshName();
        wstring var1 = ng->generateFreshName(), var2 = ng->generateFreshName(), var3 = ng->generateFreshName(), var4 = ng->generateFreshName();
        uniform_int_distribution<int> typeDist(0, 2);
        int type = typeDist(rng);
        wstringstream ss;
        ss << L"    private int " << funcName << L"() {\r\n";
        switch (type) {
        case 0:
            ss << L"        int " << var1 << L" = " << (rng() % 900 + 100) << L";\r\n"
                << L"        int " << var2 << L" = " << (rng() % 900 + 100) << L";\r\n"
                << L"        int " << var3 << L" = " << var1 << L" + " << var2 << L";\r\n"
                << L"        int " << var4 << L" = " << var3 << L" * " << (rng() % 10 + 2) << L";\r\n"
                << L"        if (" << var4 << L" < 0) { return -1; }\r\n"
                << L"        else if (" << var4 << L" > 999999) { return 1; }\r\n"
                << L"        return " << var4 << L" % 7;\r\n";
            break;
        case 1:
            ss << L"        string " << var1 << L" = \"" << generateRandomString(8) << L"\";\r\n"
                << L"        string " << var2 << L" = \"" << generateRandomString(8) << L"\";\r\n"
                << L"        int " << var3 << L" = " << var1 << L".Length + " << var2 << L".Length;\r\n"
                << L"        string " << var4 << L" = " << var1 << L" + " << var2 << L";\r\n"
                << L"        if (" << var3 << L" > 50) { return " << var3 << L" * 2; }\r\n"
                << L"        return " << var4 << L".GetHashCode() % 100;\r\n";
            break;
        case 2:
            ss << L"        int[] " << var1 << L" = new int[" << (rng() % 10 + 5) << L"];\r\n"
                << L"        int " << var2 << L" = 0;\r\n"
                << L"        for (int " << var3 << L" = 0; " << var3 << L" < " << var1 << L".Length; " << var3 << L"++) {\r\n"
                << L"            " << var1 << L"[" << var3 << L"] = (" << var3 << L" * " << (rng() % 7 + 3) << L") % 256;\r\n"
                << L"            " << var2 << L" += " << var1 << L"[" << var3 << L"];\r\n        }\r\n"
                << L"        if (" << var2 << L" > 1000) { return " << var2 << L" / 10; }\r\n"
                << L"        return " << var2 << L" % 13;\r\n";
            break;
        }
        ss << L"    }\r\n";
        return ss.str();
    }

    wstring generateJunkSubCS() {
        wstring subName = ng->generateFreshName();
        wstring var1 = ng->generateFreshName(), var2 = ng->generateFreshName();
        uniform_int_distribution<int> typeDist(0, 1);
        int type = typeDist(rng);
        wstringstream ss;
        ss << L"    private void " << subName << L"() {\r\n";
        switch (type) {
        case 0:
            ss << L"        System.DateTime " << var1 << L" = System.DateTime.Now;\r\n"
                << L"        System.TimeSpan " << var2 << L" = System.TimeSpan.FromSeconds(" << (rng() % 3600 + 1) << L");\r\n"
                << L"        System.DateTime v3 = " << var1 << L" + " << var2 << L";\r\n"
                << L"        if (v3 > " << var1 << L") { int v4 = v3.Second + " << var1 << L".Minute; }\r\n";
            break;
        case 1:
            ss << L"        int " << var1 << L" = " << (rng() % 100 + 1) << L";\r\n"
                << L"        int " << var2 << L" = 0;\r\n"
                << L"        switch (" << var1 << L" % 4) {\r\n"
                << L"            case 0: " << var2 << L" = " << var1 << L" * 3; break;\r\n"
                << L"            case 1: " << var2 << L" = " << var1 << L" * 5; break;\r\n"
                << L"            case 2: " << var2 << L" = " << var1 << L" * 7; break;\r\n"
                << L"            default: " << var2 << L" = " << var1 << L" * 11; break;\r\n        }\r\n";
            break;
        }
        ss << L"    }\r\n";
        return ss.str();
    }

    wstring generateJunkFunctionCpp() {
        wstring funcName = ng->generateFreshName();
        wstring var1 = ng->generateFreshName(), var2 = ng->generateFreshName(), var3 = ng->generateFreshName();
        uniform_int_distribution<int> typeDist(0, 2);
        int type = typeDist(rng);
        wstringstream ss;
        ss << L"    int " << funcName << L"() {\r\n";
        switch (type) {
        case 0:
            ss << L"        int " << var1 << L" = " << (rng() % 900 + 100) << L";\r\n"
                << L"        int " << var2 << L" = " << (rng() % 900 + 100) << L";\r\n"
                << L"        int " << var3 << L" = (" << var1 << L" + " << var2 << L") * " << (rng() % 10 + 2) << L";\r\n"
                << L"        if (" << var3 << L" < 0) { return -1; }\r\n"
                << L"        else if (" << var3 << L" > 999999) { return 1; }\r\n"
                << L"        return " << var3 << L" % 7;\r\n";
            break;
        case 1:
            ss << L"        int " << var1 << L"[8];\r\n"
                << L"        int " << var2 << L" = 0;\r\n"
                << L"        for (int " << var3 << L" = 0; " << var3 << L" < 8; " << var3 << L"++) {\r\n"
                << L"            " << var1 << L"[" << var3 << L"] = (" << var3 << L" * " << (rng() % 7 + 3) << L") % 256;\r\n"
                << L"            " << var2 << L" += " << var1 << L"[" << var3 << L"];\r\n        }\r\n"
                << L"        if (" << var2 << L" > 1000) { return " << var2 << L" / 10; }\r\n"
                << L"        return " << var2 << L" % 13;\r\n";
            break;
        case 2:
            ss << L"        int " << var1 << L" = 0;\r\n"
                << L"        for (int " << var2 << L" = 1; " << var2 << L" <= " << (rng() % 5 + 3) << L"; " << var2 << L"++) {\r\n"
                << L"            for (int " << var3 << L" = 1; " << var3 << L" <= " << (rng() % 5 + 3) << L"; " << var3 << L"++) {\r\n"
                << L"                " << var1 << L" += " << var2 << L" * " << var3 << L";\r\n"
                << L"                if (" << var1 << L" > 500) break;\r\n            }\r\n"
                << L"            if (" << var1 << L" > 500) break;\r\n        }\r\n"
                << L"        return " << var1 << L" % 17;\r\n";
            break;
        }
        ss << L"    }\r\n";
        return ss.str();
    }

    wstring generateJunkSubCpp() {
        wstring subName = ng->generateFreshName();
        wstring var1 = ng->generateFreshName(), var2 = ng->generateFreshName();
        uniform_int_distribution<int> typeDist(0, 1);
        int type = typeDist(rng);
        wstringstream ss;
        ss << L"    void " << subName << L"() {\r\n";
        switch (type) {
        case 0:
            ss << L"        double " << var1 << L" = " << (rng() % 100 + 1) << L"." << (rng() % 99 + 1) << L";\r\n"
                << L"        double " << var2 << L" = " << var1 << L" * " << var1 << L";\r\n"
                << L"        if (" << var2 << L" > " << (rng() % 50 + 1) << L") { double v3 = " << var2 << L" - " << var1 << L"; }\r\n";
            break;
        case 1:
            ss << L"        int " << var1 << L" = " << (rng() % 100 + 1) << L";\r\n"
                << L"        int " << var2 << L" = 0;\r\n"
                << L"        switch (" << var1 << L" % 4) {\r\n"
                << L"            case 0: " << var2 << L" = " << var1 << L" * 3; break;\r\n"
                << L"            case 1: " << var2 << L" = " << var1 << L" * 5; break;\r\n"
                << L"            case 2: " << var2 << L" = " << var1 << L" * 7; break;\r\n"
                << L"            default: " << var2 << L" = " << var1 << L" * 11; break;\r\n        }\r\n";
            break;
        }
        ss << L"    }\r\n";
        return ss.str();
    }

    vector<wstring> generateJunkBlock(int count, Lang lang = Lang::VB) {
        vector<wstring> blocks;
        uniform_int_distribution<int> typeDist(0, 1);
        for (int i = 0; i < count; i++) {
            bool wantFunc = (typeDist(rng) == 0);
            switch (lang) {
            case Lang::CSharp:
                blocks.push_back(wantFunc ? generateJunkFunctionCS() : generateJunkSubCS());
                break;
            case Lang::Cpp:
                blocks.push_back(wantFunc ? generateJunkFunctionCpp() : generateJunkSubCpp());
                break;
            default:
                blocks.push_back(wantFunc ? generateJunkFunction() : generateJunkSub());
                break;
            }
        }
        return blocks;
    }
};

struct PreScanResult {
    vector<wstring> classNames;
    vector<wstring> controlNames;
    vector<wstring> publicNames;
};

// C# namespace components discovered during the solution scan. The complete
// set is applied during the transform pass so using/global-using references in
// a different project cannot be mistaken for renameable project identifiers.
static set<wstring> g_solutionNamespaceNames;

// A member replacement is owned by its declaring class. Keep this separate
// from the legacy name-only field map so same-spelled members on unrelated
// classes cannot be rewritten merely because their names happen to match.
using ClassMemberRenameMap = map<wstring, map<wstring, wstring, less<>>, less<>>;

// Explicit cross-project member-use input. Unlike variableTypes (a project-wide
// name->type heuristic), each record is tied to one source file and one receiver.
// It carries the complete relationship needed by the token rewriter; it does not
// make any symbol renameable. Eligibility and replacement names still come from
// the existing project rename maps.
struct CrossProjectMemberBinding {
    wstring referenceFile;
    wstring receiverName;
    wstring receiverType;
    wstring declaringType;
    wstring originalMember;
    wstring replacementMember;
};
using CrossProjectMemberBindings = vector<CrossProjectMemberBinding>;

// Forward declaration: the token rewriter emits trace messages before the
// diagnostic logger implementation is defined later in this file.
static void CrossProjectTrace(const wstring& message);


// ============================================================================
// OBFUSCATION ENGINE
// ============================================================================
class ObfuscationEngine {
    GlobalNameGenerator& globalNG;
    map<wstring, wstring, less<>> classMap, methodMap, fieldMap;
    // Parameter names are tracked per callable so C# named-argument labels
    // are only rewritten when they belong to the local method/constructor.
    // A global fieldMap lookup alone is not sufficient: the same identifier
    // may also be a local variable or a parameter of an unrelated method.
    map<wstring, set<wstring>, less<>> callableParamNames;
    set<wstring> preserveSet;
    set<wstring> localClasses;
    set<wstring> localMethods;
    set<wstring> localFields;
    // Fields imported from another project because this project references them.
    // These can be rewritten on a qualified receiver even when its type is not
    // inferable by the lightweight source scanner (e.g. Context.Module).
    set<wstring> crossProjectFields;
    set<wstring> controlNames;
    wstring source;
    vector<wstring> lines;
    Lang lang;

    bool inBlockComment = false;
    bool inDirectiveContinuation = false;
    map<wstring, wstring, less<>> varToType;
    ClassMemberRenameMap classMemberMap;
    CrossProjectMemberBindings crossProjectMemberBindings; // filtered to this source file
    vector<wstring> callTargetStack;

public:
    bool excludeClassNames = false;
    bool excludeControlNames = false;
    bool excludePublicDeclarations = false;

    bool preserveMacros = true;
    bool preserveLabels = true;
    bool preserveOperators = true;
    bool preserveNamespaces = true;
    bool preserveTypedefs = true;
    bool preserveTemplates = true;
    bool skipPreprocessorZero = true;

    bool enableStringEncryption = false;
    bool shouldInjectDecryptModule = false;
    bool enableStringExclusion = false;
    bool excludeAlreadyEncrypted = true;
    vector<pair<wstring, wstring>> stringEncryptionLog;
    vector<wstring> stringExclusionList;

    bool enableDeadCode = false;
    bool mixDeadCode = false;
    int  deadCodeCount = 0;

    bool skipExternalMembers = false;

    void setCharset(ObfuscationCharset cs) { globalNG.setCharset(cs); }

private:
    set<wstring> preservedMacroParams;
    set<wstring> preservedLabels;
    set<wstring> preservedOperators;
    set<wstring> preservedNamespaces;
    set<wstring> preservedTypedefs;
    set<wstring> preservedTemplateParams;
    set<wstring> preservedAttributes;
    set<wstring> preservedConcepts;
    map<wstring, wstring, less<>> funcReturnTypes;

    bool inIfZero = false;
    int  ifZeroDepth = 0;
    bool inRawString = false;
    wstring rawStringEndSeq;
    // C# attribute lists may span multiple lines. Preserve every token in them.
    bool inCSharpAttribute = false;
    int csharpAttributeDepth = 0;

public:
    ObfuscationEngine(const wstring& src, Lang language = Lang::VB)
        : globalNG(*g_activeNameGenerator), source(src), lang(language) {
        splitLines();
    }

    void addPreserveList(const vector<wstring>& names) {
        for (const auto& n : names) {
            wstring trimmed = trimW(n);
            if (!trimmed.empty()) preserveSet.insert(trimmed);
        }
    }

    void prescanAnonymousStructs(const string& src) {
        try {
            regex anonRe(R"(\b(?:struct|class)\s*(?:[A-Za-z_]\w*)?\s*(?::[^{]*)?\{)");
            for (sregex_iterator it(src.begin(), src.end(), anonRe), endIt; it != endIt; ++it) {
                size_t open = (size_t)it->position() + it->length() - 1;
                int depth = 1; size_t i = open + 1;
                while (i < src.size() && depth > 0) {
                    if (src[i] == '{') depth++;
                    else if (src[i] == '}') depth--;
                    i++;
                }
                if (depth != 0) continue;
                string inner = src.substr(open + 1, i - open - 2);
                regex memRe(R"(\b[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*(?:\s*<[^;{}]*>)?[\s\*&]+([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*(?:=[^;{}]*)?;)");
                for (sregex_iterator m(inner.begin(), inner.end(), memRe), endM; m != endM; ++m)
                    preserveSet.insert(stringToWstring((*m)[1]));
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: anon-struct prescan failed", CLR_WARN); }
    }

    const set<wstring>& getLocalClasses() const { return localClasses; }
    const set<wstring>& getLocalMethods() const { return localMethods; }
    const set<wstring>& getLocalFields() const { return localFields; }

    const map<wstring, wstring, less<>>& getClassMap() const { return classMap; }
    const map<wstring, wstring, less<>>& getMethodMap() const { return methodMap; }
    const map<wstring, wstring, less<>>& getFieldMap() const { return fieldMap; }
    const set<wstring>& getPreserveSet() const { return preserveSet; }
    const map<wstring, set<wstring>, less<>>& getCallableParamNames() const { return callableParamNames; }

    void mergeProjectMaps(
        const map<wstring, wstring, less<>>& classes,
        const map<wstring, wstring, less<>>& methods,
        const map<wstring, wstring, less<>>& fields,
        const map<wstring, set<wstring>, less<>>& callableParams,
        const set<wstring>& importedFields = set<wstring>(),
        const map<wstring, wstring, less<>>& projectVariableTypes = map<wstring, wstring, less<>>(),
        const ClassMemberRenameMap& projectClassMembers = ClassMemberRenameMap(),
        const CrossProjectMemberBindings& memberBindings = CrossProjectMemberBindings()) {
        // Project maps contain declarations discovered in OTHER source files too.
        // The token rewriter deliberately checks localClasses/localMethods/localFields
        // before rewriting member references, so merely merging the name->obfuscated
        // maps is insufficient: a caller file would know the replacement name but
        // still classify the referenced symbol as non-local and leave it unchanged.
        // Mark every project declaration as a project-local symbol in this engine.
        for (const auto& kv : classes) {
            globalNG.rememberName(kv.first, kv.second);
            classMap.emplace(kv.first, kv.second);
            localClasses.insert(kv.first);
        }
        for (const auto& kv : methods) {
            globalNG.rememberName(kv.first, kv.second);
            methodMap.emplace(kv.first, kv.second);
            localMethods.insert(kv.first);
        }
        for (const auto& kv : fields) {
            globalNG.rememberName(kv.first, kv.second);
            fieldMap.emplace(kv.first, kv.second);
            localFields.insert(kv.first);
        }
        crossProjectFields.insert(importedFields.begin(), importedFields.end());
        for (const auto& classEntry : projectClassMembers) {
            auto& members = classMemberMap[classEntry.first];
            for (const auto& memberEntry : classEntry.second)
                members.emplace(memberEntry.first, memberEntry.second);
        }
        crossProjectMemberBindings.insert(crossProjectMemberBindings.end(),
            memberBindings.begin(), memberBindings.end());
        for (const auto& kv : projectVariableTypes) {
            // The solution-wide pass adds only variables whose declared type resolves
            // to a class in this solution. This is stronger evidence than the
            // file-local token heuristic, which may have inferred a different type.
            // Prefer the explicit project-wide declaration so a field such as
            // `private readonly ObfuscationSettings _obfuscationSettings;` remains
            // recognized when its member use occurs in another class or source file.
            varToType[kv.first] = kv.second;
        }
        for (const auto& kv : callableParams) {
            auto& names = callableParamNames[kv.first];
            names.insert(kv.second.begin(), kv.second.end());
        }
    }

    PreScanResult preScan() {
        if (lang == Lang::VB) return preScanVB();
        return preScanCLike();
    }

    void extractIdentifiers() {
        if (lang == Lang::VB) extractIdentifiersVB();
        else extractIdentifiersCLike();
    }

    wstring obfuscate() {
        wstringstream result;
        inBlockComment = false;
        inDirectiveContinuation = false;
        inIfZero = false;
        ifZeroDepth = 0;
        inCSharpAttribute = false;
        csharpAttributeDepth = 0;
        inRawString = false;
        rawStringEndSeq.clear();
        callTargetStack.clear();

        for (size_t i = 0; i < lines.size(); i++) {
            const wstring& line = lines[i];
            wstring trimmed = trimW(line);

            if (inIfZero) {
                if (!trimmed.empty() && trimmed[0] == L'#') {
                    wstring rest = trimW(trimmed.substr(1));
                    wstring dir = firstWordOf(rest);
                    if (iequals(dir, L"if") || iequals(dir, L"ifdef") || iequals(dir, L"ifndef"))
                        ifZeroDepth++;
                    else if (iequals(dir, L"endif")) {
                        ifZeroDepth--;
                        if (ifZeroDepth <= 0) inIfZero = false;
                    }
                }
                result << line << L"\r\n";
                continue;
            }

            if (skipPreprocessorZero && !inBlockComment &&
                !trimmed.empty() && trimmed[0] == L'#') {
                wstring rest = trimW(trimmed.substr(1));
                if (iequals(firstWordOf(rest), L"if")) {
                    wstring cond = trimW(rest.substr(2));
                    size_t c1 = cond.find(L"//");
                    if (c1 != wstring::npos) cond = trimW(cond.substr(0, c1));
                    size_t c2 = cond.find(L"/*");
                    if (c2 != wstring::npos) cond = trimW(cond.substr(0, c2));
                    while (cond.size() >= 2 && cond.front() == L'(' && cond.back() == L')')
                        cond = trimW(cond.substr(1, cond.size() - 2));
                    if (cond == L"0") {
                        inIfZero = true;
                        ifZeroDepth = 1;
                        result << line << L"\r\n";
                        continue;
                    }
                }
            }

            if (!inBlockComment && trimmed.empty()) { result << line << L"\r\n"; continue; }
            if (!inBlockComment && lang == Lang::VB && trimmed[0] == L'\'') { result << line << L"\r\n"; continue; }
            if (!inBlockComment && (lang == Lang::CSharp || lang == Lang::Cpp) &&
                trimmed.size() >= 2 && trimmed[0] == L'/' && trimmed[1] == L'/') {
                result << line << L"\r\n"; continue;
            }

            if (inDirectiveContinuation) {
                result << line << L"\r\n";
                wstring rtrim = line;
                while (!rtrim.empty() && iswspace(rtrim.back())) rtrim.pop_back();
                if (rtrim.empty() || rtrim.back() != L'\\') inDirectiveContinuation = false;
                continue;
            }

            if (!trimmed.empty() && trimmed[0] == L'#') {
                wstring rest = trimW(trimmed.substr(1));
                wstring dir = firstWordOf(rest);
                if (iequals(dir, L"ifdef") || iequals(dir, L"ifndef") || iequals(dir, L"undef")) {
                    wstring arg = trimW(rest.substr(dir.size()));
                    size_t sp = arg.find_first_of(L" \t/");
                    if (sp != wstring::npos) arg = arg.substr(0, sp);
                    if (!arg.empty()) preserveSet.insert(arg);
                }
                result << line << L"\r\n";
                wstring rtrim = line;
                while (!rtrim.empty() && iswspace(rtrim.back())) rtrim.pop_back();
                if (!rtrim.empty() && rtrim.back() == L'\\') inDirectiveContinuation = true;
                continue;
            }

            result << processLine(line) << L"\r\n";
        }
        return result.str();
    }

    wstring encryptStringsVB(const wstring& input) {
        if (!enableStringEncryption) return input;
        if (lang != Lang::VB) return encryptStringsCFamily(input);
        StringEncryptionHelper helper(&globalNG);
        set<wstring, less<>> exclusionSet;
        if (enableStringExclusion)
            for (const auto& ex : stringExclusionList) exclusionSet.insert(toLowerW(ex));

        vector<wstring> srcLines;
        { wstringstream ss(input); wstring l; while (getline(ss, l)) { if (!l.empty() && l.back() == L'\r') l.pop_back(); srcLines.push_back(l); } }

        vector<wstring> result;
        bool inMethod = false;
        vector<wstring> methodLines;
        vector<tuple<wstring, wstring>> topDeclarations;
        vector<tuple<wstring, wstring>> decryptCalls;
        vector<pair<size_t, wstring>> stringReplacements;
        wstring methodIndent;
        wregex methodStartRe(L"^\\s*(?:Public|Private|Friend|Protected)\\s+(?:Shared\\s+|Overrides\\s+|Overridable\\s+|MustOverride\\s+|Overloads\\s+|Shadows\\s+|Iterator\\s+|Async\\s+|Partial\\s+)*(?:Sub|Function)\\s+\\w+", regex::icase);
        wregex methodEndRe(L"^\\s*End\\s+(?:Sub|Function)\\b", regex::icase);
        auto isBase64Encoded = [](const wstring& str) -> bool {
            if (str.length() < 4) return false;
            for (wchar_t c : str) if (!(iswalnum(c) || c == L'+' || c == L'/' || c == L'=')) return false;
            return (str.length() % 4 == 0);
            };
        auto isAlreadyEncrypted = [&](const wstring& content) -> bool {
            if (!excludeAlreadyEncrypted) return false;
            if (isBase64Encoded(content)) return true;
            if (content.length() > 20) {
                size_t firstEq = content.find(L'=');
                if (firstEq != wstring::npos) {
                    bool tailOnly = true;
                    for (size_t i = firstEq; i < content.size(); i++) {
                        if (content[i] != L'=') { tailOnly = false; break; }
                    }
                    if (tailOnly && (content.size() - firstEq) <= 2 && isBase64Encoded(content))
                        return true;
                }
            }
            return false;
            };
        auto flushMethod = [&]() {
            if (methodLines.empty()) return;
            wstringstream out;
            out << methodLines[0] << L"\r\n";
            for (const auto& decl : topDeclarations)
                out << methodIndent << L"Dim " << get<0>(decl) << L" As String = \"" << get<1>(decl) << L"\"\r\n";
            for (const auto& call : decryptCalls)
                out << methodIndent << L"Dim " << get<0>(call) << L" As String = mxcncbs.ertrymn(" << get<1>(call) << L")\r\n";
            for (size_t i = 1; i < methodLines.size(); i++) {
                wstring modifiedLine = methodLines[i];
                for (const auto& r : stringReplacements) if (r.first == i) { modifiedLine = r.second; break; }
                out << modifiedLine << L"\r\n";
            }
            result.push_back(out.str());
            methodLines.clear(); topDeclarations.clear(); decryptCalls.clear(); stringReplacements.clear(); methodIndent.clear();
            };

        for (size_t idx = 0; idx < srcLines.size(); idx++) {
            wstring line = srcLines[idx];
            wstring trimmed = trimW(line);
            if (trimmed.empty() || trimmed[0] == L'\'' || trimmed[0] == L'#' ||
                trimmed.find(L"Imports ") == 0 || trimmed.find(L"<") == 0 || trimmed.find(L"DllImport") == 0) {
                if (inMethod) methodLines.push_back(line); else result.push_back(line);
                continue;
            }
            bool isMethodStart = regex_search(trimmed, methodStartRe);
            bool isMethodEnd = regex_search(trimmed, methodEndRe);
            if (isMethodStart && !inMethod) {
                inMethod = true;
                methodIndent = line.substr(0, line.find_first_not_of(L" \t")) + L"    ";
                methodLines.push_back(line);
                continue;
            }
            if (isMethodEnd && inMethod) {
                methodLines.push_back(line);
                flushMethod();
                result.push_back(line);
                inMethod = false;
                continue;
            }
            if (!inMethod) { result.push_back(line); continue; }

            wstring rebuilt; bool changed = false;
            size_t pos = 0;
            while (pos < line.size()) {
                if (line[pos] == L'"') {
                    size_t start = pos + 1, end = start;
                    wstring content;
                    bool closed = false;
                    while (end < line.size()) {
                        if (line[end] == L'"') {
                            if (end + 1 < line.size() && line[end + 1] == L'"') { content += L'"'; end += 2; continue; }
                            closed = true; break;
                        }
                        content += line[end]; end++;
                    }
                    if (closed && !content.empty() &&
                        !(enableStringExclusion && exclusionSet.count(toLowerW(content))) &&
                        !isAlreadyEncrypted(content)) {
                        wstring encB64 = helper.encryptStringW(content);
                        stringEncryptionLog.push_back({ content, encB64 });
                        wstring var1name = helper.generateVarName();
                        wstring var2name = helper.generateVarName();
                        topDeclarations.push_back({ var1name, encB64 });
                        decryptCalls.push_back({ var2name, var1name });
                        rebuilt += var2name;
                        changed = true;
                        pos = end + 1;
                        continue;
                    }
                    rebuilt += L'"' + content + (closed ? L'"' + wstring() : wstring());
                    pos = closed ? end + 1 : line.size();
                    continue;
                }
                rebuilt += line[pos]; pos++;
            }
            methodLines.push_back(line);
            if (changed) stringReplacements.push_back({ methodLines.size() - 1, rebuilt });
        }
        if (inMethod) flushMethod();

        wstringstream finalOut;
        for (auto& l : result) finalOut << l << L"\r\n";
        return finalOut.str();
    }

    wstring encryptStringsCFamily(const wstring& input) {
        StringEncryptionHelper helper(&globalNG);
        set<wstring, less<>> exclusionSet;
        if (enableStringExclusion)
            for (const auto& ex : stringExclusionList) exclusionSet.insert(toLowerW(ex));

        vector<wstring> srcLines;
        { wstringstream ss(input); wstring l; while (getline(ss, l)) { if (!l.empty() && l.back() == L'\r') l.pop_back(); srcLines.push_back(l); } }

        vector<wstring> result;
        bool inTopSetBlock = false;
        bool inMethod = false;
        int methodBraceDepth = 0;
        bool inBlockComment = false;
        vector<wstring> methodLines;
        vector<tuple<wstring, wstring>> topDeclarations;
        vector<tuple<wstring, wstring, bool>> decryptCalls;
        vector<pair<size_t, wstring>> stringReplacements;
        wstring methodIndent;

        const wstring declKeyword = (lang == Lang::Cpp) ? L"std::string " : L"string ";
        const wstring wideDeclKeyword = L"std::wstring ";
        const wstring callNs = (lang == Lang::Cpp) ? L"mxcncbs::" : L"mxcncbs.";

        wregex methodSigRe(LR"(^[\w.:<>\[\],\?&*~]+(?:\s+[\w.:<>\[\],\?&*~]+)*\s+[\w~]+\s*\([^;{}]*\)\s*(?:const\s*)?(?:override\s*)?(?:noexcept\s*)?(?:\s*:\s*[^{};]*)?(\{)?\s*$)");

        static const wchar_t* kCtrlKeywords[] = {
    L"if", L"else", L"for", L"foreach", L"while", L"switch", L"catch", L"do",
    L"using", L"lock", L"fixed", L"try", L"finally", L"case", L"break",
    L"continue", L"goto", L"throw"
        };

        auto looksLikeControl = [&](const wstring& trimmed) -> bool {
            for (auto* kw : kCtrlKeywords) {
                size_t klen = wcslen(kw);
                if (trimmed.size() == klen && trimmed == kw) return true;
                if (trimmed.size() > klen && trimmed.compare(0, klen, kw) == 0) {
                    wchar_t after = trimmed[klen];
                    if (!iswalnum(after) && after != L'_') return true;
                }
            }
            return false;
            };

        auto isBase64Encoded = [](const wstring& str) -> bool {
            if (str.length() < 16) return false;
            if (str.length() % 4 != 0) return false;
            for (wchar_t c : str) if (!(iswalnum(c) || c == L'+' || c == L'/' || c == L'=')) return false;
            return true;
            };

        auto isAlreadyEncrypted = [&](const wstring& content) -> bool {
            if (!excludeAlreadyEncrypted) return false;
            if (isBase64Encoded(content)) return true;
            if (content.length() > 20) {
                size_t firstEq = content.find(L'=');
                if (firstEq != wstring::npos) {
                    bool tailOnly = true;
                    for (size_t i = firstEq; i < content.size(); i++) {
                        if (content[i] != L'=') { tailOnly = false; break; }
                    }
                    if (tailOnly && (content.size() - firstEq) <= 2 && isBase64Encoded(content))
                        return true;
                }
            }
            return false;
            };

        auto encryptLiteralsOnLine = [&](const wstring& ln) -> wstring {
            wstring out; size_t p = 0;
            while (p < ln.size()) {
                {
                    size_t q0 = p;
                    while (q0 > 0 && iswalpha(ln[q0 - 1])) q0--;
                    wstring pfx = ln.substr(q0, p - q0);
                    if (p < ln.size() && ln[p] == L'"' &&
                        (pfx == L"R" || pfx == L"LR" || pfx == L"uR" ||
                            pfx == L"UR" || pfx == L"u8R"))
                    {
                        size_t q = p + 1;
                        while (q < ln.size() && ln[q] != L'(') q++;
                        wstring delim = ln.substr(p + 1, q - (p + 1));
                        wstring endSeq = L")" + delim + L"\"";
                        size_t e = ln.find(endSeq, q);
                        if (e == wstring::npos) { out += ln.substr(p); p = ln.size(); }
                        else { size_t stop = e + endSeq.size(); out += ln.substr(p, stop - p); p = stop; }
                        continue;
                    }
                }
                if (ln[p] == L'L' && p + 1 < ln.size() && ln[p + 1] == L'"') {
                    size_t q = p + 2; wstring content; bool closed = false;
                    while (q < ln.size()) {
                        if (ln[q] == L'\\' && q + 1 < ln.size()) { content += ln[q]; content += ln[q + 1]; q += 2; continue; }
                        if (ln[q] == L'"') { closed = true; break; }
                        content += ln[q]; q++;
                    }
                    if (closed) {
                        wstring realValue = UnescapeCFamilyString(content);
                        if (!realValue.empty() && !isAlreadyEncrypted(content) &&
                            !(enableStringExclusion && exclusionSet.count(toLowerW(realValue)))) {
                            wstring encB64 = helper.encryptStringW(realValue);
                            stringEncryptionLog.push_back({ realValue, encB64 });
                            out += callNs + L"widen(" + callNs + L"ertrymn(\"" + encB64 + L"\"))";
                            p = q + 1;
                            continue;
                        }
                        out += L"L\"" + content + L"\"";
                        p = q + 1;
                        continue;
                    }
                }
                out += ln[p]; p++;
            }
            return out;
            };

        auto flushMethod = [&]() {
            if (methodLines.empty()) return;
            wstringstream out;
            out << methodLines[0] << L"\r\n";
            for (const auto& decl : topDeclarations)
                out << methodIndent << declKeyword << get<0>(decl) << L" = \"" << get<1>(decl) << L"\";\r\n";
            for (const auto& call : decryptCalls) {
                if (lang == Lang::Cpp && get<2>(call))
                    out << methodIndent << L"static const " << wideDeclKeyword << get<0>(call) << L" = " << callNs << L"widen(" << callNs << L"ertrymn(" << get<1>(call) << L"));\r\n";
                else
                    out << methodIndent << declKeyword << get<0>(call) << L" = " << callNs << L"ertrymn(" << get<1>(call) << L");\r\n";
            }
            for (size_t i = 1; i < methodLines.size(); i++) {
                wstring modifiedLine = methodLines[i];
                for (const auto& r : stringReplacements) if (r.first == i) { modifiedLine = r.second; break; }
                out << modifiedLine << L"\r\n";
            }
            result.push_back(out.str());
            methodLines.clear(); topDeclarations.clear(); decryptCalls.clear(); stringReplacements.clear(); methodIndent.clear();
            };

        for (size_t idx = 0; idx < srcLines.size(); idx++) {
            wstring line = srcLines[idx];
            wstring trimmed = trimW(line);

            if (!inMethod) {
                int delta = BraceDelta(line, inBlockComment);

                if (lang == Lang::Cpp && trimmed.rfind(L"#define", 0) == 0 && trimmed.find(L"L\"") != wstring::npos) {
                    static const wregex defineRe(LR"(^#define\s+(\w+)\s+(L"(?:[^"\\]|\\.)*")\s*$)");
                    wsmatch dm;
                    if (regex_search(trimmed, dm, defineRe)) {
                        wstring macroName = dm[1].str();
                        wstring litToken = dm[2].str();
                        wstring content = litToken.substr(2, litToken.size() - 3);
                        wstring realValue = UnescapeCFamilyString(content);
                        if (!realValue.empty() && !isAlreadyEncrypted(content) &&
                            !(enableStringExclusion && exclusionSet.count(toLowerW(realValue)))) {
                            wstring encB64 = helper.encryptStringW(realValue);
                            stringEncryptionLog.push_back({ realValue, encB64 });
                            wstring backingName = L"k" + macroName + L"Src";
                            result.push_back(L"static const std::wstring " + backingName + L" = " + callNs + L"widen(" + callNs + L"ertrymn(\"" + encB64 + L"\"));");
                            result.push_back(L"#define " + macroName + L" " + backingName + L".c_str()");
                            continue;
                        }
                    }
                }

                {
                    static const wregex topVarRe(LR"(^static\s+const\s+(?:wchar_t\s*\*|wstring|std::wstring)\s+(\w+)\s*=\s*(L"(?:[^"\\]|\\.)*")\s*;\s*$)");
                    wsmatch vm;
                    if (regex_search(trimmed, vm, topVarRe)) {
                        wstring varName = vm[1].str();
                        wstring litToken = vm[2].str();
                        wstring content = litToken.substr(2, litToken.size() - 3);
                        wstring realValue = UnescapeCFamilyString(content);
                        if (!realValue.empty() && !isAlreadyEncrypted(content) &&
                            !(enableStringExclusion && exclusionSet.count(toLowerW(realValue)))) {
                            wstring encB64 = helper.encryptStringW(realValue);
                            stringEncryptionLog.push_back({ realValue, encB64 });
                            result.push_back(L"static const std::wstring " + varName + L" = " + callNs + L"widen(" + callNs + L"ertrymn(\"" + encB64 + L"\"));");
                            continue;
                        }
                    }
                }

                if (inTopSetBlock) {
                    result.push_back(encryptLiteralsOnLine(line));
                    if (line.find(L"};") != wstring::npos) inTopSetBlock = false;
                    continue;
                }

                {
                    static const wregex topSetOpenRe(LR"(^static\s+const\s+set\s*<\s*wstring\s*(?:,[^>]*)?>\s*\w+\s*=\s*\{)");
                    if (regex_search(trimmed, topSetOpenRe)) {
                        result.push_back(encryptLiteralsOnLine(line));
                        if (line.find(L"};") == wstring::npos) inTopSetBlock = true;
                        continue;
                    }
                }

                if (trimmed.empty() || trimmed[0] == L'#' ||
                    (trimmed.size() >= 2 && trimmed[0] == L'/' && (trimmed[1] == L'/' || trimmed[1] == L'*')) ||
                    trimmed.find(L"using ") == 0 || trimmed[0] == L'[' || trimmed.find(L"extern ") == 0) {
                    result.push_back(line);
                    continue;
                }

                wsmatch m;
                bool sigMatch = !looksLikeControl(trimmed) && regex_search(trimmed, m, methodSigRe);

                if (sigMatch && m[1].matched && delta == 1) {
                    inMethod = true; methodBraceDepth = 1;
                    methodIndent = line.substr(0, line.find_first_not_of(L" \t")) + L"    ";
                    methodLines.push_back(line);
                    continue;
                }

                if (sigMatch && !m[1].matched && delta == 0 && idx + 1 < srcLines.size()) {
                    wstring nextTrimmed = trimW(srcLines[idx + 1]);
                    if (nextTrimmed == L"{") {
                        bool savedComment = inBlockComment;
                        int braceLineDelta = BraceDelta(srcLines[idx + 1], inBlockComment);
                        if (braceLineDelta == 1) {
                            inMethod = true; methodBraceDepth = 1;
                            methodIndent = line.substr(0, line.find_first_not_of(L" \t")) + L"    ";
                            methodLines.push_back(line + L"\r\n" + srcLines[idx + 1]);
                            idx++;
                            continue;
                        }
                        inBlockComment = savedComment;
                    }
                }

                result.push_back(line);
                continue;
            }

            wstring rebuilt; bool changed = false;
            size_t pos = 0;
            while (pos < line.size()) {
                {
                    size_t p = pos;
                    while (p > 0 && iswalpha(line[p - 1])) p--;
                    wstring pfx = line.substr(p, pos - p);
                    if (line[pos] == L'"' &&
                        (pfx == L"R" || pfx == L"LR" || pfx == L"uR" ||
                            pfx == L"UR" || pfx == L"u8R"))
                    {
                        size_t q = pos + 1;
                        while (q < line.size() && line[q] != L'(') q++;
                        wstring delim = line.substr(pos + 1, q - (pos + 1));
                        wstring endSeq = L")" + delim + L"\"";
                        size_t e = line.find(endSeq, q);
                        if (e == wstring::npos) { rebuilt += line.substr(pos); pos = line.size(); }
                        else { size_t stop = e + endSeq.size(); rebuilt += line.substr(pos, stop - pos); pos = stop; }
                        continue;
                    }
                }

                {
                    size_t p = pos;
                    bool hasDollar = false, hasAt = false;
                    size_t q = p;
                    while (q < line.size() && q - p < 2 && (line[q] == L'$' || line[q] == L'@')) {
                        if (line[q] == L'$') hasDollar = true; else hasAt = true;
                        q++;
                    }
                    if ((hasDollar || hasAt) && q < line.size() && line[q] == L'"') {
                        bool verbatim = hasAt;
                        bool interpolated = hasDollar;
                        size_t i = q + 1;
                        int exprDepth = 0;
                        while (i < line.size()) {
                            wchar_t c = line[i];
                            if (exprDepth > 0) {
                                if (c == L'"') {
                                    size_t j = i + 1;
                                    while (j < line.size()) {
                                        if (line[j] == L'\\' && j + 1 < line.size()) { j += 2; continue; }
                                        if (line[j] == L'"') { j++; break; }
                                        j++;
                                    }
                                    i = j; continue;
                                }
                                if (c == L'{') { exprDepth++; i++; continue; }
                                if (c == L'}') { exprDepth--; i++; continue; }
                                i++; continue;
                            }
                            if (interpolated && c == L'{') {
                                if (i + 1 < line.size() && line[i + 1] == L'{') { i += 2; continue; }
                                exprDepth = 1; i++; continue;
                            }
                            if (interpolated && c == L'}' && i + 1 < line.size() && line[i + 1] == L'}') { i += 2; continue; }
                            if (c == L'"') {
                                if (verbatim && i + 1 < line.size() && line[i + 1] == L'"') { i += 2; continue; }
                                i++; break;
                            }
                            if (!verbatim && c == L'\\' && i + 1 < line.size()) { i += 2; continue; }
                            i++;
                        }
                        rebuilt += line.substr(pos, i - pos);
                        pos = i;
                        continue;
                    }
                }

                if (line[pos] == L'\'') {
                    size_t j = pos + 1;
                    if (j < line.size() && line[j] == L'\\') j++;
                    if (j < line.size()) j++;
                    if (j < line.size() && line[j] == L'\'') j++;
                    rebuilt += line.substr(pos, j - pos);
                    pos = j;
                    continue;
                }

                if (line[pos] == L'"') {

                    size_t start = pos + 1, end = start;
                    wstring content;
                    bool closed = false;

                    while (end < line.size()) {
                        if (line[end] == L'\\' && end + 1 < line.size()) { content += line[end]; content += line[end + 1]; end += 2; continue; }
                        if (line[end] == L'"') { closed = true; break; }
                        content += line[end]; end++;
                    }

                    wstring realValue = UnescapeCFamilyString(content);

                    bool isRawString = false;
                    bool isPlainWide = false;
                    bool skipLiteral = false;
                    size_t pfxStart = pos;
                    {
                        size_t pfxEnd = pos;
                        pfxStart = pfxEnd;
                        while (pfxStart > 0 && iswalpha(line[pfxStart - 1])) pfxStart--;
                        wstring pfx = line.substr(pfxStart, pfxEnd - pfxStart);
                        if (pfx == L"R" || pfx == L"LR" || pfx == L"uR" || pfx == L"UR" || pfx == L"u8R")
                            isRawString = true;
                        else if (pfx == L"$" || pfx == L"$@" || pfx == L"@$" || pfx == L"@")
                            skipLiteral = true;
                        else if (pfx == L"L")
                            isPlainWide = true;
                        else if (pfx == L"u" || pfx == L"U" || pfx == L"u8")
                            skipLiteral = true;
                    }

                    bool isConcatFragment = false;
                    bool isArrayInit = false;
                    bool isCaseLabel = false;
                    if (closed) {
                        wstring before = line.substr(0, pfxStart);
                        wstring after = line.substr(end + 1);
                        bool beforeBlank = trimW(before).empty();
                        bool afterBlank = trimW(after).empty();
                        auto endsWithLiteral = [](const wstring& t) -> bool {
                            size_t e = t.size();
                            while (e > 0 && iswspace(t[e - 1])) e--;
                            while (e > 0 && (t[e - 1] == L';' || t[e - 1] == L')' || t[e - 1] == L',')) e--;
                            while (e > 0 && iswspace(t[e - 1])) e--;
                            return e > 0 && t[e - 1] == L'"';
                            };
                        auto startsWithLiteral = [](const wstring& t) -> bool {
                            size_t b = 0;
                            while (b < t.size() && iswspace(t[b])) b++;
                            size_t k = b;
                            while (k < t.size() && iswalpha(t[k])) k++;
                            return k < t.size() && t[k] == L'"';
                            };
                        auto prevCodeLine = [&](int p0) -> wstring {
                            for (int p = p0; p >= 0; p--) {
                                wstring pt = trimW(srcLines[p]);
                                if (pt.empty() || (pt.size() >= 2 && pt[0] == L'/' && pt[1] == L'/')) continue;
                                return pt;
                            }
                            return L"";
                            };
                        auto nextCodeLine = [&](size_t n0) -> wstring {
                            for (size_t n = n0; n < srcLines.size(); n++) {
                                wstring nt = trimW(srcLines[n]);
                                if (nt.empty() || (nt.size() >= 2 && nt[0] == L'/' && nt[1] == L'/')) continue;
                                return nt;
                            }
                            return L"";
                            };
                        {
                            size_t j = end + 1;
                            while (j < line.size() && iswspace(line[j])) j++;
                            size_t k = j;
                            while (k < line.size() && iswalpha(line[k])) k++;
                            if (k < line.size() && line[k] == L'"') isConcatFragment = true;
                        }
                        if (!isConcatFragment) {
                            if (beforeBlank && afterBlank)
                                isConcatFragment = endsWithLiteral(prevCodeLine((int)idx - 1))
                                || startsWithLiteral(nextCodeLine(idx + 1));
                            else if (afterBlank)
                                isConcatFragment = startsWithLiteral(nextCodeLine(idx + 1));
                            else if (beforeBlank)
                                isConcatFragment = endsWithLiteral(prevCodeLine((int)idx - 1));
                        }

                        wstring beforeTrim = trimW(before);
                        if (!beforeTrim.empty() && beforeTrim.back() == L'=') {
                            wstring lhs = trimW(beforeTrim.substr(0, beforeTrim.size() - 1));
                            if (!lhs.empty() && lhs.back() == L']') isArrayInit = true;
                        }

                        if (beforeTrim.size() >= 4 && beforeTrim.compare(beforeTrim.size() - 4, 4, L"case") == 0 &&
                            (beforeTrim.size() == 4 || !(iswalnum(beforeTrim[beforeTrim.size() - 5]) || beforeTrim[beforeTrim.size() - 5] == L'_'))) {
                            wstring afterTrim2 = trimW(after);
                            if (!afterTrim2.empty() && afterTrim2[0] == L':' && (afterTrim2.size() < 2 || afterTrim2[1] != L':'))
                                isCaseLabel = true;
                        }
                    }

                    if (closed && !realValue.empty() && !isRawString && !skipLiteral && !isConcatFragment && !isArrayInit && !isCaseLabel &&

                        !(enableStringExclusion && exclusionSet.count(toLowerW(realValue))) &&

                        !isAlreadyEncrypted(content)) {

                        if (isPlainWide && !rebuilt.empty() && rebuilt.back() == L'L') rebuilt.pop_back();

                        wstring encB64 = helper.encryptStringW(realValue);
                        stringEncryptionLog.push_back({ realValue, encB64 });
                        wstring var1name = helper.generateVarName();
                        wstring var2name = helper.generateVarName();
                        topDeclarations.push_back({ var1name, encB64 });
                        decryptCalls.push_back({ var2name, var1name, isPlainWide });
                        rebuilt += (lang == Lang::Cpp) ? (var2name + L".c_str()") : var2name;
                        changed = true;
                        pos = end + 1;
                        continue;
                    }

                    rebuilt += L'"' + content + (closed ? L'"' + wstring() : wstring());
                    pos = closed ? end + 1 : line.size();
                    continue;
                }

                rebuilt += line[pos]; pos++;
            }

            methodLines.push_back(line);
            if (changed) stringReplacements.push_back({ methodLines.size() - 1, rebuilt });

            methodBraceDepth += BraceDelta(line, inBlockComment);
            if (methodBraceDepth <= 0) {
                flushMethod();
                inMethod = false;
            }
        }
        if (inMethod) flushMethod();

        wstringstream finalOut;
        for (auto& l : result) finalOut << l << L"\r\n";
        return finalOut.str();
    }

    wstring injectDecryptModule(const wstring& code) {
        if (!enableStringEncryption || !shouldInjectDecryptModule) return code;
        if (lang == Lang::CSharp) return code + injectDecryptModuleCS();
        if (lang == Lang::Cpp) {
            wstring module = injectDecryptModuleCpp();
            size_t insertPos = 0;
            wstringstream ss(code);
            wstring ln;
            size_t off = 0;
            while (getline(ss, ln)) {
                wstring t = trimW(ln);
                if (!t.empty() && t[0] == L'\uFEFF') t.erase(0, 1);
                bool isDirective = t.rfind(L"#include", 0) == 0 ||
                    t.rfind(L"#pragma", 0) == 0 ||
                    t.rfind(L"using namespace", 0) == 0;
                bool isSkippable = t.empty() ||
                    (t.size() >= 2 && t[0] == L'/' && (t[1] == L'/' || t[1] == L'*')) ||
                    t[0] == L'#';
                if (isDirective) {
                    insertPos = off + ln.size() + 1;
                }
                else if (!isSkippable) {
                    break;
                }
                off += ln.size() + 1;
            }
            return code.substr(0, insertPos) + module + code.substr(insertPos);
        }

        wstring module = L"\r\n' ==========================================\r\n"
            L"' Decryption Module (Injected by Obfuscator)\r\n"
            L"' Matches the AES-256-CFB8 logic used to encrypt strings above\r\n"
            L"' ==========================================\r\n"
            L"Module mxcncbs\r\n"
            L"    Private Shared ReadOnly ms As Byte() = New Byte() {\r\n"
            L"        &HAD, &HFB, &H58, &H5A, &HEB, &H1C, &H42, &H23,\r\n"
            L"        &HE2, &H34, &H8E, &H3D, &H6C, &H61, &HA8, &H9D\r\n"
            L"    }\r\n"
            L"    Private Shared ReadOnly key As Byte() = New Byte() {\r\n"
            L"        &H2E, &HBE, &H5C, &HCD, &H94, &H6C, &HB2, &HB5,\r\n"
            L"        &H78, &H3A, &H20, &H26, &H49, &H87, &H5F, &H26,\r\n"
            L"        &H23, &HB8, &H59, &H1E, &HCF, &H9D, &H27, &HA,\r\n"
            L"        &HE3, &H92, &H1C, &H89, &H45, &H25, &H26, &H9\r\n"
            L"    }\r\n"
            L"    Private Shared aesAlg As System.Security.Cryptography.Aes = Nothing\r\n"
            L"\r\n"
            L"    Shared Sub New()\r\n"
            L"        aesAlg = System.Security.Cryptography.Aes.Create()\r\n"
            L"        aesAlg.Key = key\r\n"
            L"        aesAlg.IV = ms\r\n"
            L"        aesAlg.Mode = System.Security.Cryptography.CipherMode.CFB\r\n"
            L"        aesAlg.FeedbackSize = 8\r\n"
            L"        aesAlg.Padding = System.Security.Cryptography.PaddingMode.PKCS7\r\n"
            L"    End Sub\r\n"
            L"\r\n"
            L"    Public Function ertrymn(ByVal ewwer As String) As String\r\n"
            L"        Try\r\n"
            L"            If ewwer Is Nothing OrElse ewwer.Length <= 0 Then\r\n"
            L"                Return \"\"\r\n"
            L"            End If\r\n"
            L"            Dim mnmbnbn As Byte() = Convert.FromBase64String(ewwer)\r\n"
            L"            Dim sfds As System.Security.Cryptography.ICryptoTransform = aesAlg.CreateDecryptor(aesAlg.Key, aesAlg.IV)\r\n"
            L"            Using wewesd As New System.IO.MemoryStream(mnmbnbn)\r\n"
            L"                Using uiiiu As New System.Security.Cryptography.CryptoStream(wewesd, sfds, System.Security.Cryptography.CryptoStreamMode.Read)\r\n"
            L"                    Using errt As New System.IO.StreamReader(uiiiu)\r\n"
            L"                        Return errt.ReadToEnd()\r\n"
            L"                    End Using\r\n"
            L"                End Using\r\n"
            L"            End Using\r\n"
            L"        Catch ex As Exception\r\n"
            L"            Return \"\"\r\n"
            L"        End Try\r\n"
            L"    End Function\r\n"
            L"End Module\r\n";
        return code + module;
    }

    wstring injectDecryptModuleCS() {
        return
            L"\r\n\r\n// ==========================================\r\n"
            L"// Decryption Module (Injected by Obfuscator)\r\n"
            L"// Matches the AES-256-CFB8 logic used to encrypt strings above\r\n"
            L"// ==========================================\r\n"
            L"internal static class mxcncbs\r\n"
            L"{\r\n"
            L"    private static readonly byte[] ms = new byte[] {\r\n"
            L"        0xAD, 0xFB, 0x58, 0x5A, 0xEB, 0x1C, 0x42, 0x23,\r\n"
            L"        0xE2, 0x34, 0x8E, 0x3D, 0x6C, 0x61, 0xA8, 0x9D\r\n"
            L"    };\r\n"
            L"    private static readonly byte[] key = new byte[] {\r\n"
            L"        0x2E, 0xBE, 0x5C, 0xCD, 0x94, 0x6C, 0xB2, 0xB5,\r\n"
            L"        0x78, 0x3A, 0x20, 0x26, 0x49, 0x87, 0x5F, 0x26,\r\n"
            L"        0x23, 0xB8, 0x59, 0x1E, 0xCF, 0x9D, 0x27, 0x0A,\r\n"
            L"        0xE3, 0x92, 0x1C, 0x89, 0x45, 0x25, 0x26, 0x09\r\n"
            L"    };\r\n"
            L"    private static readonly System.Security.Cryptography.Aes aesAlg;\r\n"
            L"\r\n"
            L"    static mxcncbs()\r\n"
            L"    {\r\n"
            L"        aesAlg = System.Security.Cryptography.Aes.Create();\r\n"
            L"        aesAlg.Key = key;\r\n"
            L"        aesAlg.IV = ms;\r\n"
            L"        aesAlg.Mode = System.Security.Cryptography.CipherMode.CFB;\r\n"
            L"        aesAlg.FeedbackSize = 8;\r\n"
            L"        aesAlg.Padding = System.Security.Cryptography.PaddingMode.PKCS7;\r\n"
            L"    }\r\n"
            L"\r\n"
            L"    public static string ertrymn(string ewwer)\r\n"
            L"    {\r\n"
            L"        try\r\n"
            L"        {\r\n"
            L"            if (string.IsNullOrEmpty(ewwer)) return \"\";\r\n"
            L"            byte[] mnmbnbn = System.Convert.FromBase64String(ewwer);\r\n"
            L"            using (var sfds = aesAlg.CreateDecryptor(aesAlg.Key, aesAlg.IV))\r\n"
            L"            using (var wewesd = new System.IO.MemoryStream(mnmbnbn))\r\n"
            L"            {\r\n"
            L"                byte[] plain;\r\n"
            L"                using (var uiiiu = new System.Security.Cryptography.CryptoStream(wewesd, sfds, System.Security.Cryptography.CryptoStreamMode.Read))\r\n"
            L"                using (var buf = new System.IO.MemoryStream())\r\n"
            L"                {\r\n"
            L"                    uiiiu.CopyTo(buf);\r\n"
            L"                    plain = buf.ToArray();\r\n"
            L"                }\r\n"
            L"                if (plain.Length > 0)\r\n"
            L"                {\r\n"
            L"                    int pad = plain[plain.Length - 1];\r\n"
            L"                    if (pad > 0 && pad <= 16 && pad <= plain.Length)\r\n"
            L"                    {\r\n"
            L"                        bool ok = true;\r\n"
            L"                        for (int i = plain.Length - pad; i < plain.Length; i++)\r\n"
            L"                            if (plain[i] != pad) { ok = false; break; }\r\n"
            L"                        if (ok) System.Array.Resize(ref plain, plain.Length - pad);\r\n"
            L"                    }\r\n"
            L"                }\r\n"
            L"                return System.Text.Encoding.UTF8.GetString(plain);\r\n"
            L"            }\r\n"
            L"        }\r\n"
            L"        catch (System.Exception)\r\n"
            L"        {\r\n"
            L"            return \"\";\r\n"
            L"        }\r\n"
            L"    }\r\n"
            L"}\r\n";
    }

    wstring injectDecryptModuleCpp() {
        return
            L"\r\n// ==========================================\r\n"
            L"// Decryption Module (Injected by Obfuscator)\r\n"
            L"// Matches the AES-256-CFB8 logic used to encrypt strings above.\r\n"
            L"// Requires <windows.h>, <wincrypt.h>, <string>, <vector>.\r\n"
            L"// ==========================================\r\n"
            L"#pragma comment(lib, \"advapi32.lib\")\r\n"
            L"class mxcncbs {\r\n"
            L"    static const unsigned char ms[16];\r\n"
            L"    static const unsigned char key[32];\r\n"
            L"\r\n"
            L"    static std::vector<unsigned char> base64Decode(const std::string& s) {\r\n"
            L"        static const std::string b64 = \"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/\";\r\n"
            L"        std::vector<unsigned char> out;\r\n"
            L"        int val = 0, bits = -8;\r\n"
            L"        for (unsigned char c : s) {\r\n"
            L"            if (c == '=') break;\r\n"
            L"            size_t p = b64.find((char)c);\r\n"
            L"            if (p == std::string::npos) continue;\r\n"
            L"            val = (val << 6) + (int)p;\r\n"
            L"            bits += 6;\r\n"
            L"            if (bits >= 0) {\r\n"
            L"                out.push_back((unsigned char)((val >> bits) & 0xFF));\r\n"
            L"                bits -= 8;\r\n"
            L"            }\r\n"
            L"        }\r\n"
            L"        return out;\r\n"
            L"    }\r\n"
            L"\r\n"
            L"    static bool aesEncryptBlock(HCRYPTKEY hKey, const unsigned char* in, unsigned char* out) {\r\n"
            L"        DWORD len = 16;\r\n"
            L"        unsigned char temp[16];\r\n"
            L"        memcpy(temp, in, 16);\r\n"
            L"        if (!CryptEncrypt(hKey, 0, FALSE, 0, temp, &len, 16)) return false;\r\n"
            L"        memcpy(out, temp, 16);\r\n"
            L"        return true;\r\n"
            L"    }\r\n"
            L"\r\n"
            L"    static std::wstring utf8ToWide(const std::string& s) {\r\n"
            L"        std::wstring out;\r\n"
            L"        out.reserve(s.size());\r\n"
            L"        size_t i = 0;\r\n"
            L"        while (i < s.size()) {\r\n"
            L"            unsigned char c = (unsigned char)s[i];\r\n"
            L"            unsigned int cp = 0;\r\n"
            L"            int extra = 0;\r\n"
            L"            if (c < 0x80) { cp = c; extra = 0; }\r\n"
            L"            else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }\r\n"
            L"            else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }\r\n"
            L"            else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }\r\n"
            L"            else { i++; continue; }\r\n"
            L"            if (i + (size_t)extra >= s.size()) break;\r\n"
            L"            bool ok = true;\r\n"
            L"            for (int k = 1; k <= extra; k++) {\r\n"
            L"                unsigned char cc = (unsigned char)s[i + k];\r\n"
            L"                if ((cc & 0xC0) != 0x80) { ok = false; break; }\r\n"
            L"                cp = (cp << 6) | (cc & 0x3F);\r\n"
            L"            }\r\n"
            L"            if (!ok) { i++; continue; }\r\n"
            L"            i += (size_t)extra + 1;\r\n"
            L"            if (sizeof(wchar_t) == 2 && cp > 0xFFFF) {\r\n"
            L"                cp -= 0x10000;\r\n"
            L"                out += (wchar_t)(0xD800 + (cp >> 10));\r\n"
            L"                out += (wchar_t)(0xDC00 + (cp & 0x3FF));\r\n"
            L"            }\r\n"
            L"            else {\r\n"
            L"                out += (wchar_t)cp;\r\n"
            L"            }\r\n"
            L"        }\r\n"
            L"        return out;\r\n"
            L"    }\r\n"
            L"\r\n"
            L"public:\r\n"
            L"    static std::wstring widen(const std::string& ewwer) {\r\n"
            L"        return utf8ToWide(ewwer);\r\n"
            L"    }\r\n"
            L"\r\n"
            L"    static std::string ertrymn(const std::string& ewwer) {\r\n"
            L"        if (ewwer.empty()) return \"\";\r\n"
            L"        std::vector<unsigned char> cipher = base64Decode(ewwer);\r\n"
            L"        if (cipher.empty()) return \"\";\r\n"
            L"\r\n"
            L"        HCRYPTPROV hProv = NULL; HCRYPTKEY hKey = NULL;\r\n"
            L"        if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) return \"\";\r\n"
            L"        struct { BLOBHEADER header; DWORD keySize; unsigned char keyBytes[32]; } keyBlob;\r\n"
            L"        keyBlob.header.bType = PLAINTEXTKEYBLOB;\r\n"
            L"        keyBlob.header.bVersion = CUR_BLOB_VERSION;\r\n"
            L"        keyBlob.header.reserved = 0;\r\n"
            L"        keyBlob.header.aiKeyAlg = CALG_AES_256;\r\n"
            L"        keyBlob.keySize = 32;\r\n"
            L"        memcpy(keyBlob.keyBytes, key, 32);\r\n"
            L"        if (!CryptImportKey(hProv, (BYTE*)&keyBlob, sizeof(keyBlob), 0, 0, &hKey)) { CryptReleaseContext(hProv, 0); return \"\"; }\r\n"
            L"        DWORD mode = CRYPT_MODE_ECB;\r\n"
            L"        CryptSetKeyParam(hKey, KP_MODE, (BYTE*)&mode, 0);\r\n"
            L"\r\n"
            L"        unsigned char feedback[16];\r\n"
            L"        memcpy(feedback, ms, 16);\r\n"
            L"        std::vector<unsigned char> plain; plain.reserve(cipher.size());\r\n"
            L"        for (size_t i = 0; i < cipher.size(); i++) {\r\n"
            L"            unsigned char encFeedback[16];\r\n"
            L"            if (!aesEncryptBlock(hKey, feedback, encFeedback)) break;\r\n"
            L"            unsigned char cipherByte = cipher[i];\r\n"
            L"            unsigned char plainByte = cipherByte ^ encFeedback[0];\r\n"
            L"            plain.push_back(plainByte);\r\n"
            L"            memmove(feedback, feedback + 1, 15);\r\n"
            L"            feedback[15] = cipherByte;\r\n"
            L"        }\r\n"
            L"        CryptDestroyKey(hKey);\r\n"
            L"        CryptReleaseContext(hProv, 0);\r\n"
            L"\r\n"
            L"        if (plain.empty()) return \"\";\r\n"
            L"        unsigned char padLen = plain.back();\r\n"
            L"        if (padLen > 0 && padLen <= 16 && (size_t)padLen <= plain.size()) plain.resize(plain.size() - padLen);\r\n"
            L"        return std::string(plain.begin(), plain.end());\r\n"
            L"    }\r\n"
            L"};\r\n"
            L"const unsigned char mxcncbs::ms[16] = { 0xAD, 0xFB, 0x58, 0x5A, 0xEB, 0x1C, 0x42, 0x23, 0xE2, 0x34, 0x8E, 0x3D, 0x6C, 0x61, 0xA8, 0x9D };\r\n"
            L"const unsigned char mxcncbs::key[32] = { 0x2E, 0xBE, 0x5C, 0xCD, 0x94, 0x6C, 0xB2, 0xB5, 0x78, 0x3A, 0x20, 0x26, 0x49, 0x87, 0x5F, 0x26, 0x23, 0xB8, 0x59, 0x1E, 0xCF, 0x9D, 0x27, 0x0A, 0xE3, 0x92, 0x1C, 0x89, 0x45, 0x25, 0x26, 0x09 };\r\n";
    }

    wstring injectDeadCode(const wstring& obfuscated) {
        if (!enableDeadCode || deadCodeCount <= 0) return obfuscated;
        if (lang != Lang::VB) return injectDeadCodeCFamily(obfuscated);
        DeadCodeGenerator dcGen(&globalNG);
        auto junkBlocks = dcGen.generateJunkBlock(deadCodeCount);
        string utf8Result = wstringToString(obfuscated);
        regex classStartRe(R"(\b(?:Public|Private|Friend|Protected)\s+Class\s+(\w+))", regex::icase);
        regex classEndRe(R"(\bEnd\s+Class\b)", regex::icase);
        vector<pair<size_t, size_t>> classRanges;
        smatch m;
        string::const_iterator searchStart(utf8Result.cbegin());
        while (regex_search(searchStart, utf8Result.cend(), m, classStartRe)) {
            size_t classStart = m.position() + (searchStart - utf8Result.cbegin());
            string::const_iterator endSearch = m.suffix().first;
            smatch endM;
            if (regex_search(endSearch, utf8Result.cend(), endM, classEndRe)) {
                size_t classEnd = endM.position() + (endSearch - utf8Result.cbegin());
                classRanges.push_back({ classStart, classEnd });
                searchStart = endM.suffix().first;
            }
            else break;
        }
        if (classRanges.empty()) return obfuscated;
        wstringstream newResult;
        size_t lastPos = 0;
        for (auto& range : classRanges) {
            newResult << stringToWstring(utf8Result.substr(lastPos, range.first - lastPos));
            wstring classBody = stringToWstring(utf8Result.substr(range.first, range.second - range.first));
            if (mixDeadCode) newResult << injectMixedDeadCode(classBody, junkBlocks);
            else {
                size_t firstNewline = classBody.find(L'\r\n');
                if (firstNewline != wstring::npos) {
                    int totalJunk = (int)junkBlocks.size();
                    int topCount = totalJunk / 2 + (totalJunk % 2);
                    newResult << classBody.substr(0, firstNewline + 1);
                    for (int i = 0; i < topCount; i++) newResult << junkBlocks[i];
                    newResult << classBody.substr(firstNewline + 1);
                    for (int i = topCount; i < totalJunk; i++) newResult << junkBlocks[i];
                }
                else newResult << classBody;
            }
            lastPos = range.second;
        }
        newResult << stringToWstring(utf8Result.substr(lastPos));
        return newResult.str();
    }

private:
    wstring injectMixedDeadCode(const wstring& classBody, const vector<wstring>& junkBlocks) {
        vector<wstring> bodyLines;
        { wstringstream ss(classBody); wstring l; while (getline(ss, l)) { if (!l.empty() && l.back() == L'\r') l.pop_back(); bodyLines.push_back(l); } }
        if (bodyLines.empty()) return classBody;
        wregex memberEndRe(L"^\\s*End\\s+(?:Sub|Function|Property)\\b", regex::icase);
        vector<size_t> insertPoints;
        for (size_t i = 0; i < bodyLines.size(); i++) if (regex_search(bodyLines[i], memberEndRe)) insertPoints.push_back(i);
        wstringstream out;
        if (insertPoints.empty()) {
            for (auto& l : bodyLines) out << l << L"\r\n";
            for (auto& b : junkBlocks) out << b;
            return out.str();
        }
        size_t junkIdx = 0;
        size_t nextInsertSlot = 0;
        for (size_t i = 0; i < bodyLines.size(); i++) {
            out << bodyLines[i] << L"\r\n";
            if (nextInsertSlot < insertPoints.size() && i == insertPoints[nextInsertSlot]) {
                if (junkIdx < junkBlocks.size()) { out << junkBlocks[junkIdx]; junkIdx++; }
                nextInsertSlot++;
            }
        }
        while (junkIdx < junkBlocks.size()) { out << junkBlocks[junkIdx]; junkIdx++; }
        return out.str();
    }

    wstring injectDeadCodeCFamily(const wstring& obfuscated) {
        DeadCodeGenerator dcGen(&globalNG);
        auto junkBlocks = dcGen.generateJunkBlock(deadCodeCount, lang);

        wregex classStartRe(LR"(\b(?:class|struct)\s+(\w+)\b[^{};]*\{)");
        vector<pair<size_t, size_t>> classRanges;
        wsmatch m;
        wstring::const_iterator searchStart(obfuscated.cbegin());
        while (regex_search(searchStart, obfuscated.cend(), m, classStartRe)) {
            size_t matchStart = (size_t)(m[0].first - obfuscated.cbegin());
            size_t openBracePos = (size_t)(m[0].second - obfuscated.cbegin()) - 1;
            size_t closeBracePos = FindMatchingBrace(obfuscated, openBracePos);
            if (closeBracePos == wstring::npos) break;
            classRanges.push_back({ matchStart, closeBracePos });
            searchStart = obfuscated.cbegin() + closeBracePos + 1;
        }
        if (classRanges.empty()) return obfuscated;

        wstringstream newResult;
        size_t lastPos = 0;
        for (auto& range : classRanges) {
            newResult << obfuscated.substr(lastPos, range.first - lastPos);
            wstring classBody = obfuscated.substr(range.first, range.second - range.first + 1);
            if (mixDeadCode) newResult << injectMixedDeadCodeCFamily(classBody, junkBlocks);
            else {
                size_t openPos = classBody.find(L'{');
                if (openPos != wstring::npos) {
                    int totalJunk = (int)junkBlocks.size();
                    int topCount = totalJunk / 2 + (totalJunk % 2);
                    newResult << classBody.substr(0, openPos + 1) << L"\r\n";
                    for (int i = 0; i < topCount; i++) newResult << junkBlocks[i];
                    newResult << classBody.substr(openPos + 1);
                    for (int i = topCount; i < totalJunk; i++) newResult << junkBlocks[i];
                }
                else newResult << classBody;
            }
            lastPos = range.second + 1;
        }
        newResult << obfuscated.substr(lastPos);
        return newResult.str();
    }

    wstring injectMixedDeadCodeCFamily(const wstring& classBody, const vector<wstring>& junkBlocks) {
        vector<wstring> bodyLines;
        { wstringstream ss(classBody); wstring l; while (getline(ss, l)) { if (!l.empty() && l.back() == L'\r') l.pop_back(); bodyLines.push_back(l); } }
        if (bodyLines.empty()) return classBody;

        bool inBlockComment = false;
        int depth = 0;
        vector<size_t> insertPoints;
        for (size_t i = 0; i < bodyLines.size(); i++) {
            int before = depth;
            depth += BraceDelta(bodyLines[i], inBlockComment);
            if (i > 0 && before > 1 && depth == 1) insertPoints.push_back(i);
        }

        wstringstream out;
        if (insertPoints.empty()) {
            for (auto& l : bodyLines) out << l << L"\r\n";
            for (auto& b : junkBlocks) out << b;
            return out.str();
        }
        size_t junkIdx = 0, nextSlot = 0;
        for (size_t i = 0; i < bodyLines.size(); i++) {
            out << bodyLines[i] << L"\r\n";
            if (nextSlot < insertPoints.size() && i == insertPoints[nextSlot]) {
                if (junkIdx < junkBlocks.size()) { out << junkBlocks[junkIdx]; junkIdx++; }
                nextSlot++;
            }
        }
        while (junkIdx < junkBlocks.size()) { out << junkBlocks[junkIdx]; junkIdx++; }
        return out.str();
    }

private:
    void splitLines() {
        wstringstream ss(source);
        wstring line;
        while (getline(ss, line)) {
            if (!line.empty() && line.back() == L'\r') line.pop_back();
            lines.push_back(line);
        }
    }

    bool isReservedHere(const wstring& name) {
        return isReserved(name, lang) || name.empty();
    }

    PreScanResult preScanVB() {
        PreScanResult result;
        string srcUtf8 = wstringToString(source);
        try {
            regex classRe(R"(\b(Public|Private|Friend|Protected)\s+Class\s+(\w+))", regex::icase);
            smatch m;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m, classRe)) {
                wstring vis = stringToWstring(m[1]);
                wstring name = stringToWstring(m[2]);
                if (!isReservedHere(name)) {
                    result.classNames.push_back(name);
                    if (iequals(vis, L"Public")) result.publicNames.push_back(name);
                }
                searchStart = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB prescan class regex failed"), CLR_WARN); }

        try {
            regex controlAsRe(R"(\b(?:Private|Public|Friend|Protected|Dim)\s+(?:ReadOnly\s+|Shared\s+|Static\s+|WithEvents\s+)*(\w+)\s+As\s+(?:Button|TextBox|ComboBox|ListBox|Label|CheckBox|RadioButton|Panel|GroupBox|TabControl|TabPage|DataGridView|PictureBox|Timer|ProgressBar|TrackBar|NumericUpDown|DateTimePicker|MonthCalendar|RichTextBox|MaskedTextBox|LinkLabel|SplitContainer|TreeView|ListView|ToolStrip|MenuStrip|StatusStrip|ContextMenuStrip|ToolTip|ErrorProvider|HelpProvider|ImageList|NotifyIcon|HScrollBar|VScrollBar|ContextMenu|MainMenu|MenuItem|StatusBar|ToolBar|Form|UserControl|ContainerControl|ScrollableControl|FlowLayoutPanel|TableLayoutPanel|SplitterPanel)\b)", regex::icase);
            smatch m2;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m2, controlAsRe)) {
                result.controlNames.push_back(stringToWstring(m2[1]));
                searchStart = m2.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB prescan control regex failed"), CLR_WARN); }
        return result;
    }

    void extractIdentifiersVB() {
        string srcUtf8 = wstringToString(source);
        try {
            regex classRe(R"(\b(Public|Private|Friend|Protected)\s+Class\s+(\w+))", regex::icase);
            smatch m;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m, classRe)) {
                wstring vis = stringToWstring(m[1]);
                wstring name = stringToWstring(m[2]);
                if (!isReservedHere(name) && !preserveSet.count(name)) {
                    if (excludePublicDeclarations && iequals(vis, L"Public")) preserveSet.insert(name);
                    else {
                        localClasses.insert(name);
                        if (!excludeClassNames) classMap[name] = globalNG.getObfuscatedName(name);
                    }
                }
                searchStart = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB class regex failed"), CLR_WARN); }

        try {
            regex methodRe(R"(\b(Public|Private|Friend|Protected)\b((?:\s+(?:Shared|Overrides|Overridable|MustOverride|Overloads|Shadows|Iterator|Async|Partial))*)\s+(?:Sub|Function)\s+(\w+))", regex::icase);
            wregex overridesWord(LR"(\bOverrides\b)", regex::icase);
            smatch m;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m, methodRe)) {
                wstring visibility = stringToWstring(m[1]);
                wstring modifiers = stringToWstring(m[2]);
                wstring name = stringToWstring(m[3]);
                bool isOverride = regex_search(modifiers, overridesWord);
                if (!isReservedHere(name) && !preserveSet.count(name) && !iequals(name, L"New")) {
                    if (isOverride) preserveSet.insert(name);
                    else if (excludePublicDeclarations && iequals(visibility, L"Public")) preserveSet.insert(name);
                    else {
                        localMethods.insert(name);
                        methodMap[name] = globalNG.getObfuscatedName(name);
                    }
                }
                searchStart = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB method regex failed"), CLR_WARN); }

        try {
            regex fieldRe(R"(\b(Public|Private|Friend|Protected)\s+(?:ReadOnly\s+|Shared\s+|Static\s+|WithEvents\s+)*(\w+)(?=\s+As|\s*=|\s*$))", regex::icase);
            smatch m;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m, fieldRe)) {
                wstring visibility = stringToWstring(m[1]);
                wstring name = stringToWstring(m[2]);
                if (isReservedHere(name) || preserveSet.count(name)) { searchStart = m.suffix().first; continue; }
                if (iequals(name, L"Sub") || iequals(name, L"Function") || iequals(name, L"Class") ||
                    iequals(name, L"Property") || iequals(name, L"Event") || iequals(name, L"Enum") ||
                    iequals(name, L"Structure") || iequals(name, L"Interface") || iequals(name, L"Module") ||
                    iequals(name, L"Get") || iequals(name, L"Set") || iequals(name, L"AddHandler") ||
                    iequals(name, L"RemoveHandler") || iequals(name, L"RaiseEvent")) {
                    searchStart = m.suffix().first; continue;
                }
                if (excludePublicDeclarations && iequals(visibility, L"Public")) {
                    preserveSet.insert(name); searchStart = m.suffix().first; continue;
                }
                if (!methodMap.count(name) && !classMap.count(name)) {
                    localFields.insert(name);
                    fieldMap[name] = globalNG.getObfuscatedName(name);
                }
                searchStart = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB field regex failed"), CLR_WARN); }

        try {
            regex localVarRe(R"(\bDim\s+(\w+))", regex::icase);
            smatch m;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m, localVarRe)) {
                wstring name = stringToWstring(m[1]);
                if (!isReservedHere(name) && !preserveSet.count(name) &&
                    !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                    localFields.insert(name);
                    fieldMap[name] = globalNG.getObfuscatedName(name);
                }
                searchStart = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB Dim regex failed"), CLR_WARN); }

        try {
            regex forEachRe(R"(\bFor\s+Each\s+(\w+)\s+As)", regex::icase);
            regex forRe(R"(\bFor\s+(\w+)\s+As)", regex::icase);
            smatch m;
            for (int pass = 0; pass < 2; pass++) {
                const regex& re = (pass == 0) ? forEachRe : forRe;
                string::const_iterator searchStart(srcUtf8.cbegin());
                while (regex_search(searchStart, srcUtf8.cend(), m, re)) {
                    wstring name = stringToWstring(m[1]);
                    if (!isReservedHere(name) && !preserveSet.count(name) &&
                        !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                        localFields.insert(name);
                        fieldMap[name] = globalNG.getObfuscatedName(name);
                    }
                    searchStart = m.suffix().first;
                }
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB For regex failed"), CLR_WARN); }

        try {
            regex catchRe(R"(\bCatch\s+(\w+)(?:\s+As)?)", regex::icase);
            smatch m;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m, catchRe)) {
                wstring name = stringToWstring(m[1]);
                if (!isReservedHere(name) && !preserveSet.count(name) &&
                    !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                    localFields.insert(name);
                    fieldMap[name] = globalNG.getObfuscatedName(name);
                }
                searchStart = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB Catch regex failed"), CLR_WARN); }

        try {
            regex lambdaRe(R"((?:Sub|Function)\s*\(\s*(\w+)(?:\s*,\s*(\w+))*\s*\))", regex::icase);
            smatch m;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m, lambdaRe)) {
                for (size_t i = 1; i < m.size(); i++) {
                    if (m[i].matched) {
                        wstring name = stringToWstring(m[i]);
                        if (!isReservedHere(name) && !preserveSet.count(name) && !isFrameworkMember(name) &&
                            !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                            localFields.insert(name);
                            fieldMap[name] = globalNG.getObfuscatedName(name);
                        }
                    }
                }
                searchStart = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB lambda regex failed"), CLR_WARN); }

        try {
            regex controlAsRe(R"(\b(?:Private|Public|Friend|Protected|Dim)\s+(?:ReadOnly\s+|Shared\s+|Static\s+|WithEvents\s+)*(\w+)\s+As\s+(?:Button|TextBox|ComboBox|ListBox|Label|CheckBox|RadioButton|Panel|GroupBox|TabControl|TabPage|DataGridView|PictureBox|Timer|ProgressBar|TrackBar|NumericUpDown|DateTimePicker|MonthCalendar|RichTextBox|MaskedTextBox|LinkLabel|SplitContainer|TreeView|ListView|ToolStrip|MenuStrip|StatusStrip|ContextMenuStrip|ToolTip|ErrorProvider|HelpProvider|ImageList|NotifyIcon|HScrollBar|VScrollBar|ContextMenu|MainMenu|MenuItem|StatusBar|ToolBar|Form|UserControl|ContainerControl|ScrollableControl|FlowLayoutPanel|TableLayoutPanel|SplitterPanel)\b)", regex::icase);
            smatch m;
            string::const_iterator searchStart(srcUtf8.cbegin());
            while (regex_search(searchStart, srcUtf8.cend(), m, controlAsRe)) {
                wstring name = stringToWstring(m[1]);
                controlNames.insert(name);
                if (excludeControlNames) {
                    fieldMap.erase(name);
                    localFields.erase(name);
                }
                searchStart = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: VB control regex failed"), CLR_WARN); }
    }

    static wstring stripToBaseType(const wstring& typeFrag) {
        return firstWordOf(typeFrag);
    }

    static wstring trimTypeFragment(const wstring& typeFrag) {
        wstring fullType = typeFrag;
        while (!fullType.empty() &&
            (fullType.back() == L'*' || fullType.back() == L'&' || iswspace(fullType.back())))
            fullType.pop_back();
        size_t firstNonWs = fullType.find_first_not_of(L" \t\r\n");
        if (firstNonWs != wstring::npos) fullType = fullType.substr(firstNonWs);
        return fullType;
    }

    static bool hasPrecedingOverrideModifier(const string& src, size_t matchStart) {
        size_t boundary = 0;
        for (size_t i = matchStart; i-- > 0; ) {
            char c = src[i];
            if (c == ';' || c == '{' || c == '}') { boundary = i + 1; break; }
        }
        if (boundary >= matchStart) return false;
        if (matchStart - boundary > 4096) boundary = matchStart - 4096;
        string window = src.substr(boundary, matchStart - boundary);
        try {
            static const regex overrideWord(R"(\boverride\b)");
            return regex_search(window, overrideWord);
        }
        catch (const regex_error&) { return false; }
    }

    static size_t findMatchingParen(const string& s, size_t openPos) {
        int depth = 0;
        size_t i = openPos;
        while (i < s.size()) {
            char c = s[i];
            if (c == '(') { depth++; i++; continue; }
            if (c == ')') { depth--; if (depth == 0) return i; i++; continue; }
            if (c == '"') {
                bool isRaw = i > 0 && s[i - 1] == 'R' &&
                    (i < 2 || !(isalnum((unsigned char)s[i - 2]) || s[i - 2] == '_'));
                if (isRaw) {
                    size_t delimStart = i + 1, j = delimStart;
                    bool validDelim = true;
                    while (j < s.size() && s[j] != '(') {
                        char dc = s[j];
                        if (isspace((unsigned char)dc) || dc == ')' || dc == '\\' || dc == '"' || (j - delimStart) >= 16) {
                            validDelim = false; break;
                        }
                        j++;
                    }
                    if (validDelim && j < s.size() && s[j] == '(') {
                        string delim = s.substr(delimStart, j - delimStart);
                        string endSeq = ")" + delim + "\"";
                        size_t endMarker = s.find(endSeq, j + 1);
                        i = (endMarker == string::npos) ? s.size() : endMarker + endSeq.size();
                        continue;
                    }
                }
                i++;
                while (i < s.size()) {
                    if (s[i] == '\\' && i + 1 < s.size()) { i += 2; continue; }
                    if (s[i] == '"') { i++; break; }
                    i++;
                }
                continue;
            }
            if (c == '\'') {
                i++;
                while (i < s.size()) {
                    if (s[i] == '\\' && i + 1 < s.size()) { i += 2; continue; }
                    if (s[i] == '\'') { i++; break; }
                    i++;
                }
                continue;
            }
            if (c == '/' && i + 1 < s.size() && s[i + 1] == '/') {
                while (i < s.size() && s[i] != '\r\n') i++;
                continue;
            }
            if (c == '/' && i + 1 < s.size() && s[i + 1] == '*') {
                size_t end = s.find("*/", i + 2);
                i = (end == string::npos) ? s.size() : end + 2;
                continue;
            }
            i++;
        }
        return string::npos;
    }

    static vector<wstring> splitParams(const wstring& args) {
        vector<wstring> parts;
        int depth = 0;
        size_t start = 0;
        for (size_t i = 0; i < args.size(); i++) {
            wchar_t c = args[i];
            if (c == L'<' || c == L'(' || c == L'[') depth++;
            else if (c == L'>' || c == L')' || c == L']') { if (depth > 0) depth--; }
            else if (c == L',' && depth == 0) {
                parts.push_back(args.substr(start, i - start));
                start = i + 1;
            }
        }
        if (start < args.size()) parts.push_back(args.substr(start));
        return parts;
    }

    void registerParamNames(const wstring& argsStr, const wstring& callableName = L"") {
        if (argsStr.empty()) return;
        for (wstring chunk : splitParams(argsStr)) {
            size_t eq = chunk.find(L'=');
            if (eq != wstring::npos) chunk = chunk.substr(0, eq);
            chunk = trimW(chunk);
            if (chunk.empty()) continue;
            vector<wstring> words;
            size_t i = 0;
            while (i < chunk.size()) {
                if (iswalpha(chunk[i]) || chunk[i] == L'_') {
                    size_t s = i;
                    while (i < chunk.size() && (iswalnum(chunk[i]) || chunk[i] == L'_')) i++;
                    words.push_back(chunk.substr(s, i - s));
                }
                else i++;
            }
            if (words.size() < 2) continue;
            wstring name = words.back();
            if (isReservedHere(name) || preserveSet.count(name) || isFrameworkMember(name)) continue;

            // Keep the owner-to-parameter relationship. This is what lets the
            // C# named-argument rewrite distinguish `SomeLocalMethod(value: ...)`
            // from an unrelated/external API call that happens to use `value`.
            if (!callableName.empty()) callableParamNames[callableName].insert(name);

            // Preserve the declared receiver type for member-call resolution.
            // Without this, `StarterContext context` is treated as an unknown
            // receiver and `context.SomeMethod()` is left untouched when the
            // method declaration lives in another project file.
            if (words.size() >= 2) {
                const wstring& declaredType = words[words.size() - 2];
                if (!declaredType.empty() && !isStatementWord(declaredType, lang) &&
                    !iequals(declaredType, L"var")) {
                    varToType[name] = declaredType;
                }
            }

            if (!methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                localFields.insert(name);
                fieldMap[name] = globalNG.getObfuscatedName(name);
            }
        }
    }

    PreScanResult preScanCLike() {
        PreScanResult result;
        string srcUtf8 = wstringToString(source);
        smatch m;
        try {
            if (lang == Lang::CSharp) {
                regex classRe(R"(\b(?:public\s+|private\s+|protected\s+|internal\s+|static\s+|sealed\s+|abstract\s+|partial\s+)*\b(?:class|struct|interface|enum)\s+(\w+))");
                string::const_iterator s1(srcUtf8.cbegin());
                while (regex_search(s1, srcUtf8.cend(), m, classRe)) {
                    wstring name = stringToWstring(m[1]);
                    if (!isReservedHere(name)) result.classNames.push_back(name);
                    s1 = m.suffix().first;
                }
                try {
                    regex pubClassRe(R"(\bpublic\s+(?:static\s+|sealed\s+|abstract\s+|partial\s+)*(?:class|struct|interface|enum)\s+(\w+))");
                    string::const_iterator s2(srcUtf8.cbegin());
                    while (regex_search(s2, srcUtf8.cend(), m, pubClassRe)) {
                        wstring name = stringToWstring(m[1]);
                        if (!isReservedHere(name)) result.publicNames.push_back(name);
                        s2 = m.suffix().first;
                    }
                }
                catch (const regex_error&) { LogMessage(wstring(L"WARN: C# prescan public regex failed"), CLR_WARN); }
            }
            else {
                regex classRe(R"(\b(?:class|struct)\s+(\w+))");
                string::const_iterator s1(srcUtf8.cbegin());
                while (regex_search(s1, srcUtf8.cend(), m, classRe)) {
                    wstring name = stringToWstring(m[1]);
                    if (!isReservedHere(name)) result.classNames.push_back(name);
                    s1 = m.suffix().first;
                }
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: prescan class regex failed"), CLR_WARN); }
        return result;
    }

    void applyPublicExclusionCSharp() {
        string srcUtf8 = wstringToString(source);
        smatch m;
        try {
            regex r1(R"(\bpublic\s+(?:static\s+|sealed\s+|abstract\s+|partial\s+)*(?:class|struct|interface|enum)\s+(\w+))");
            string::const_iterator s1(srcUtf8.cbegin());
            while (regex_search(s1, srcUtf8.cend(), m, r1)) {
                wstring name = stringToWstring(m[1]);
                if (!isReservedHere(name)) preserveSet.insert(name);
                s1 = m.suffix().first;
            }

            regex r2(R"(\bpublic\s+(?:static\s+|virtual\s+|override\s+|abstract\s+|sealed\s+|async\s+|extern\s+|unsafe\s+|new\s+|partial\s+)*[A-Za-z_][\w\.<>\[\],\?\s]{0,256}?\s+(\w+)\s*\()");
            s1 = srcUtf8.cbegin();
            while (regex_search(s1, srcUtf8.cend(), m, r2)) {
                wstring name = stringToWstring(m[1]);
                if (!isReservedHere(name)) preserveSet.insert(name);
                s1 = m.suffix().first;
            }

            regex r3(R"(\bpublic\s+(?:static\s+|readonly\s+|const\s+|volatile\s+|new\s+)*[A-Za-z_][\w\.<>\[\],\?]{0,256}\s+(\w+)\s*(?:=[^;]*;|\{))");
            s1 = srcUtf8.cbegin();
            while (regex_search(s1, srcUtf8.cend(), m, r3)) {
                wstring name = stringToWstring(m[1]);
                if (!isReservedHere(name)) preserveSet.insert(name);
                s1 = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: C# public-exclude regex failed"), CLR_WARN); }
    }

    void preserveDefineNames() {
        if (lang == Lang::VB) return;
        try {
            wregex defineRe(LR"(^\s*#\s*define\s+([A-Za-z_]\w*))");
            for (const auto& srcLine : lines) {
                wsmatch dm;
                if (regex_search(srcLine, dm, defineRe)) {
                    if (dm.size() >= 2 && dm[1].matched && !dm[1].str().empty())
                        preserveSet.insert(dm[1].str());
                }
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: #define preserve regex failed"), CLR_WARN); }
    }

    void prescanMacros() {
        if (!preserveMacros) return;
        bool inDefine = false;
        try {
            wregex wordRe(LR"([A-Za-z_]\w*)");
            for (const auto& srcLine : lines) {
                wstring trimmed = trimW(srcLine);
                if (!inDefine && trimmed.size() >= 2 && trimmed[0] == L'#' &&
                    iequals(firstWordOf(trimmed.substr(1)), L"define")) {
                    inDefine = true;
                }
                if (inDefine) {
                    for (auto it = wsregex_iterator(srcLine.begin(), srcLine.end(), wordRe);
                        it != wsregex_iterator(); ++it) {
                        wstring word = (*it)[0];
                        if (!word.empty()) {
                            preservedMacroParams.insert(word);
                            preserveSet.insert(word);
                        }
                    }
                    wstring rtrim = srcLine;
                    while (!rtrim.empty() && iswspace(rtrim.back())) rtrim.pop_back();
                    if (rtrim.empty() || rtrim.back() != L'\\') inDefine = false;
                }
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: #define prescan regex failed", CLR_WARN); }
    }

    void prescanLabels(const string& src) {
        if (!preserveLabels) return;
        try {
            regex gotoRe(R"(\bgoto\s+([A-Za-z_]\w*)\s*;)");
            for (sregex_iterator it(src.begin(), src.end(), gotoRe), end; it != end; ++it) {
                wstring name = stringToWstring((*it)[1]);
                preservedLabels.insert(name);
                preserveSet.insert(name);
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: goto prescan regex failed", CLR_WARN); }
    }

    void prescanOperators(const string& src) {
        if (!preserveOperators) return;
        try {
            regex opRe(R"(\boperator\s*([A-Za-z_]\w*(?:\s*<[^<>]*>)?|[<>=!+\-*/%^&|~]+))");
            for (sregex_iterator it(src.begin(), src.end(), opRe), end; it != end; ++it) {
                wstring name = stringToWstring((*it)[1]);
                if (name.empty() || !iswalpha(name[0])) continue;
                if (iequals(name, L"new") || iequals(name, L"delete")) continue;
                preservedOperators.insert(name);
                preserveSet.insert(name);
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: operator prescan regex failed", CLR_WARN); }
    }

    void prescanNamespaces(const string& src) {
        if (!preserveNamespaces) return;
        try {
            // C# namespaces are dotted names and may be file-scoped. Protect
            // every component, not just the first token after `namespace`.
            // This also protects the namespace components when they occur in
            // qualified namespace references in the same source file.
            const regex nsRe(
                R"(\bnamespace\s+([A-Za-z_]\w*(?:\s*\.\s*[A-Za-z_]\w*)*))");
            for (sregex_iterator it(src.begin(), src.end(), nsRe), end; it != end; ++it) {
                string qualified = (*it)[1].str();
                regex partRe(R"([A-Za-z_]\w*)");
                for (sregex_iterator part(qualified.begin(), qualified.end(), partRe), partEnd;
                    part != partEnd; ++part) {
                    wstring name = stringToWstring((*part).str());
                    if (isReservedHere(name)) continue;
                    preservedNamespaces.insert(name);
                    preserveSet.insert(name);
                    if (lang == Lang::CSharp)
                        g_solutionNamespaceNames.insert(name);
                }
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: namespace prescan regex failed", CLR_WARN); }
    }

    void prescanUsingTypedef(const string& src) {
        if (!preserveTypedefs) return;
        try {
            regex usingRe(R"(\busing\s+([A-Za-z_]\w*)\s*=)");
            for (sregex_iterator it(src.begin(), src.end(), usingRe), end; it != end; ++it) {
                wstring name = stringToWstring((*it)[1]);
                preservedTypedefs.insert(name);
                preserveSet.insert(name);
            }
            regex typedefRe(R"(\btypedef\s+[\w:<>,\s\*&]{1,1024}?\b([A-Za-z_]\w*)\s*;)");
            for (sregex_iterator it(src.begin(), src.end(), typedefRe), end; it != end; ++it) {
                wstring name = stringToWstring((*it)[1]);
                preservedTypedefs.insert(name);
                preserveSet.insert(name);
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: typedef/using prescan regex failed", CLR_WARN); }
    }

    void prescanTemplateParams(const string& src) {
        if (!preserveTemplates) return;
        try {
            regex tmplRe(R"(\btemplate\s*<((?:[^<>]|<(?:[^<>]|<[^<>]*>)*>)*)>)");
            for (sregex_iterator it(src.begin(), src.end(), tmplRe), end; it != end; ++it) {
                wstring params = stringToWstring((*it)[1]);
                vector<wstring> parts;
                int depth = 0;
                wstring cur;
                for (wchar_t c : params) {
                    if (c == L'<') { depth++; cur += c; }
                    else if (c == L'>') { depth--; cur += c; }
                    else if (c == L',' && depth == 0) { parts.push_back(cur); cur.clear(); }
                    else cur += c;
                }
                if (!cur.empty()) parts.push_back(cur);
                for (auto& p : parts) {
                    wstring t = p;
                    size_t eq = t.find(L'=');
                    if (eq != wstring::npos) t = t.substr(0, eq);
                    vector<wstring> words;
                    size_t ii = 0;
                    while (ii < t.size()) {
                        if (iswalpha(t[ii]) || t[ii] == L'_') {
                            size_t s = ii;
                            while (ii < t.size() && (iswalnum(t[ii]) || t[ii] == L'_')) ii++;
                            words.push_back(t.substr(s, ii - s));
                        }
                        else ii++;
                    }
                    for (int w = (int)words.size() - 1; w >= 0; w--) {
                        const wstring& cand = words[w];
                        if (iequals(cand, L"typename") || iequals(cand, L"class") ||
                            iequals(cand, L"auto") || isReservedHere(cand) || cand.size() < 1)
                            continue;
                        preservedTemplateParams.insert(cand);
                        preserveSet.insert(cand);
                        break;
                    }
                }
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: template prescan regex failed", CLR_WARN); }
    }

    void prescanStructuredBindings(const string& src) {
        try {
            regex sbRe(R"(\bauto\s*(?:&&?|const)?\s*\[([^\]]+)\]\s*=)");
            for (sregex_iterator it(src.begin(), src.end(), sbRe), end; it != end; ++it) {
                wstring names = stringToWstring((*it)[1]);
                size_t start = 0;
                for (size_t i = 0; i <= names.size(); i++) {
                    if (i != names.size() && names[i] != L',') continue;
                    wstring n = trimW(names.substr(start, i - start));
                    start = i + 1;
                    while (!n.empty() && (n[0] == L'&' || n[0] == L'*' || iswspace(n[0]))) n.erase(0, 1);
                    if (n.empty() || isReservedHere(n) || isFrameworkMember(n)) continue;
                    if (methodMap.count(n) || classMap.count(n) || fieldMap.count(n)) continue;
                    localFields.insert(n);
                    fieldMap[n] = globalNG.getObfuscatedName(n);
                }
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: structured-binding prescan failed", CLR_WARN); }
    }

    void prescanLambdas(const string& src) {
        try {
            regex lamRe(R"(\]\s*\(([^()]*)\)\s*(?:mutable\s+)?(?:->\s*[^{]+)?\{)");
            for (sregex_iterator it(src.begin(), src.end(), lamRe), end; it != end; ++it) {
                wstring argsStr = stringToWstring((*it)[1]);
                registerParamNames(argsStr);
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: lambda prescan regex failed", CLR_WARN); }
    }

    void prescanConcepts(const string& src) {
        try {
            regex ccRe(R"(\bconcept\s+([A-Za-z_]\w*)\s*=)");
            for (sregex_iterator it(src.begin(), src.end(), ccRe), end; it != end; ++it) {
                wstring name = stringToWstring((*it)[1]);
                preservedConcepts.insert(name);
                preserveSet.insert(name);
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: concept prescan regex failed", CLR_WARN); }
    }

    void prescanAttributes(const string& src) {
        try {
            regex atRe(R"(\[\[\s*([A-Za-z_]\w*))");
            for (sregex_iterator it(src.begin(), src.end(), atRe), end; it != end; ++it) {
                wstring name = stringToWstring((*it)[1]);
                preservedAttributes.insert(name);
                preserveSet.insert(name);
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: attribute prescan regex failed", CLR_WARN); }
    }

    void prescanMultiDeclarators(const string& src) {
        try {
            regex declRe(R"(\b(?:int|long|short|char|bool|float|double|unsigned|signed|auto|size_t|wchar_t|char8_t|char16_t|char32_t)\s+((?:[A-Za-z_]\w*\s*,\s*)+[A-Za-z_]\w*)\s*[;=])");
            for (sregex_iterator it(src.begin(), src.end(), declRe), end; it != end; ++it) {
                wstring list = stringToWstring((*it)[1]);
                size_t start = 0;
                for (size_t i = 0; i <= list.size(); i++) {
                    if (i != list.size() && list[i] != L',') continue;
                    wstring n = trimW(list.substr(start, i - start));
                    start = i + 1;
                    while (!n.empty() && (n[0] == L'&' || n[0] == L'*' || iswspace(n[0]))) n.erase(0, 1);
                    size_t br = n.find(L'[');
                    if (br != wstring::npos) n = n.substr(0, br);
                    if (n.empty() || isReservedHere(n) || isFrameworkMember(n)) continue;
                    if (methodMap.count(n) || classMap.count(n) || fieldMap.count(n)) continue;
                    localFields.insert(n);
                    fieldMap[n] = globalNG.getObfuscatedName(n);
                }
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: multi-declarator prescan failed", CLR_WARN); }
    }

    void prescanAutoReturn(const string& src) {
        try {
            regex arRe(R"(\bauto\s+([A-Za-z_]\w*)\s*=\s*([A-Za-z_]\w*)\s*\()");
            for (sregex_iterator it(src.begin(), src.end(), arRe), end; it != end; ++it) {
                wstring name = stringToWstring((*it)[1]);
                wstring func = stringToWstring((*it)[2]);
                auto fit = funcReturnTypes.find(func);
                if (fit == funcReturnTypes.end() || fit->second.empty()) continue;
                varToType[name] = fit->second;
            }
        }
        catch (const regex_error&) { LogMessage(L"WARN: auto-return prescan failed", CLR_WARN); }
    }

    void extractIdentifiersCLike() {
        preserveDefineNames();
        if (lang == Lang::CSharp && excludePublicDeclarations) applyPublicExclusionCSharp();
        string srcUtf8 = wstringToString(source);

        if (lang == Lang::CSharp || lang == Lang::Cpp) {
            // The Preserve namespaces option applies to C# as well as C++.
            // Previously this scan only ran for C++, so namespace components
            // such as BitMono.Core.Renaming could enter the identifier maps.
            prescanNamespaces(srcUtf8);
        }

        if (lang == Lang::Cpp) {
            prescanMacros();
            prescanAnonymousStructs(srcUtf8);
            prescanLabels(srcUtf8);
            prescanOperators(srcUtf8);
            prescanUsingTypedef(srcUtf8);
            prescanTemplateParams(srcUtf8);
            prescanStructuredBindings(srcUtf8);
            prescanLambdas(srcUtf8);
            prescanConcepts(srcUtf8);
            prescanAttributes(srcUtf8);
            prescanMultiDeclarators(srcUtf8);
        }

        smatch m;

        try {
            if (lang == Lang::CSharp) {
                regex classRe(R"(\b(?:public\s+|private\s+|protected\s+|internal\s+|static\s+|sealed\s+|abstract\s+|partial\s+|file\s+)*\b(?:class|struct|interface|enum|record(?:\s+(?:class|struct))?)\s+(\w+))");
                string::const_iterator s1(srcUtf8.cbegin());
                while (regex_search(s1, srcUtf8.cend(), m, classRe)) {
                    wstring name = stringToWstring(m[1]);
                    if (!isReservedHere(name) && !preserveSet.count(name)) {
                        localClasses.insert(name);
                        if (!excludeClassNames) classMap[name] = globalNG.getObfuscatedName(name);
                    }
                    s1 = m.suffix().first;
                }
            }
            else {
                regex classRe(R"(\b(class|struct)\s+(\w+))");
                string::const_iterator s1(srcUtf8.cbegin());
                while (regex_search(s1, srcUtf8.cend(), m, classRe)) {
                    wstring name = stringToWstring(m[2]);
                    if (!isReservedHere(name) && !preserveSet.count(name)) {
                        localClasses.insert(name);
                        if (!excludeClassNames) classMap[name] = globalNG.getObfuscatedName(name);
                    }
                    s1 = m.suffix().first;
                }
                regex enumRe(R"(\benum\s+(?:class\s+|struct\s+)?(\w+))");
                s1 = srcUtf8.cbegin();
                while (regex_search(s1, srcUtf8.cend(), m, enumRe)) {
                    wstring name = stringToWstring(m[1]);
                    if (!isReservedHere(name) && !preserveSet.count(name)) {
                        localClasses.insert(name);
                        if (!excludeClassNames) classMap[name] = globalNG.getObfuscatedName(name);
                    }
                    s1 = m.suffix().first;
                }
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: class extraction regex failed (skipping)"), CLR_WARN); }

        try {
            regex funcHeadRe(
                R"(\b([A-Za-z_]\w*(?:\s*(?:::|\.)\s*[A-Za-z_]\w*)*(?:\s*<[^<>;{}]{0,512}>)?[\s\r\*&\[\]]{1,512})(~?[A-Za-z_]\w*)\s*\()"
            );
            regex funcTailRe(
                R"(^\s*(?:const\s*)?(override\s*)?(?:final\s*)?(?:noexcept\s*)?(?:\{|;))"
            );
            string::const_iterator s1(srcUtf8.cbegin());
            while (regex_search(s1, srcUtf8.cend(), m, funcHeadRe)) {
                size_t headStart = (size_t)(m[0].first - srcUtf8.cbegin());
                size_t openParenPos = (size_t)(m[0].second - srcUtf8.cbegin()) - 1;
                size_t closeParenPos = findMatchingParen(srcUtf8, openParenPos);
                if (closeParenPos == string::npos) { s1 = srcUtf8.cbegin() + openParenPos + 1; continue; }
                string restUtf8 = srcUtf8.substr(closeParenPos + 1);
                smatch tailM;
                if (!regex_search(restUtf8, tailM, funcTailRe)) { s1 = srcUtf8.cbegin() + headStart + 1; continue; }
                wstring typeFrag = stringToWstring(m[1]);
                wstring name = stringToWstring(m[2]);
                wstring argsStr = stringToWstring(srcUtf8.substr(openParenPos + 1, closeParenPos - openParenPos - 1));
                wstring baseType = stripToBaseType(typeFrag);
                bool nameIsDtor = !name.empty() && name[0] == L'~';
                wstring bareName = nameIsDtor ? name.substr(1) : name;
                bool trailingOverride = tailM[1].matched;
                bool precedingOverride = hasPrecedingOverrideModifier(srcUtf8, headStart);
                bool isOverrideMethod = trailingOverride || precedingOverride;
                bool isGenuineDeclaration = !isStatementWord(baseType, lang);
                bool isCtorOrDtorShaped = nameIsDtor || isModifierOnlyWord(baseType, lang);

                if (isGenuineDeclaration) {
                    if (!isCtorOrDtorShaped) {
                        bool nameRejected = isReservedHere(bareName) || preserveSet.count(bareName) || bareName.empty();

                        // FIX 2: widen the event-handler signature check so every
                        // `(object, <Something>EventArgs [<T>])` method is preserved
                        // unconditionally for C#. This is the standing safety net that
                        // stops `OnMouseLeftButtonDown`, `OnBorderMouseDown`,
                        // `OnHandleMouseDown`, `OnMoveOverlayMouseDown`, and every
                        // other XAML/WinForms-wired handler from being renamed without
                        // a matching rewrite on the XAML side.
                        if (!nameRejected && lang == Lang::CSharp) {
                            static const regex eventHandlerParamRe(
                                R"(\(\s*object\s+\w+\s*,\s*[A-Za-z_]\w*EventArgs(?:\s*<[^>]*>)?\s+\w+\s*\))");
                            string paramText = srcUtf8.substr(openParenPos, closeParenPos - openParenPos + 1);
                            if (regex_match(paramText, eventHandlerParamRe)) {
                                preserveSet.insert(bareName);
                                nameRejected = true;
                                LogMessage(L"XAML pairing: preserving \"" + bareName + L"\" (event-handler signature).", CLR_TEXT_DIM);
                            }
                        }

                        if (isOverrideMethod) { preserveSet.insert(bareName); nameRejected = true; }
                        if (isFrameworkMember(bareName)) nameRejected = true;

                        if (!nameRejected && !methodMap.count(bareName) && !classMap.count(bareName)) {
                            localMethods.insert(bareName);
                            methodMap[bareName] = globalNG.getObfuscatedName(bareName);
                            funcReturnTypes[bareName] = trimTypeFragment(typeFrag);
                        }

                        if (lang == Lang::CSharp) {
                            const wchar_t* verdict = isFrameworkMember(bareName) ? L"framework" : (nameRejected ? L"preserved" : L"will rename");
                            LogMessage(L"method candidate: " + bareName + L" [" + verdict + L"]", CLR_TEXT_DIM);
                        }
                    }
                    registerParamNames(argsStr, bareName);
                }
                s1 = srcUtf8.cbegin() + closeParenPos + 1;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: function extraction regex failed (skipping)"), CLR_WARN); }

        try {
            wstring modifiers = (lang == Lang::CSharp)
                ? L"(?:public\\s+|private\\s+|protected\\s+|internal\\s+|static\\s+|readonly\\s+|const\\s+|volatile\\s+|new\\s+)*"
                : L"(?:static\\s+|const\\s+|mutable\\s+|volatile\\s+|inline\\s+)*";
            string modifiersN = wstringToString(modifiers);
            string pattern = R"(\b)" + modifiersN +
                R"(([A-Za-z_]\w*(?:\s*(?:::|\.)\s*[A-Za-z_]\w*)*(?:\s*<[^<>;{}]{0,512}>)?[\*&]*)\s+(\w+)\s*(?:=[^;\r\n]{0,4096})?;)";
            regex fieldRe(pattern);
            string::const_iterator s1(srcUtf8.cbegin());
            while (regex_search(s1, srcUtf8.cend(), m, fieldRe)) {
                wstring typeFrag = stringToWstring(m[1]);
                wstring name = stringToWstring(m[2]);
                wstring baseType = stripToBaseType(typeFrag);
                bool reject = isStatementWord(baseType, lang) || isReservedHere(name) ||
                    preserveSet.count(name) || name.empty() || isFrameworkMember(name);
                if (!name.empty() && !isStatementWord(baseType, lang)) {
                    wstring fullType = trimTypeFragment(typeFrag);
                    if (fullType == L"var") {
                        static const regex varCastRe(R"(=\s*\(\s*([A-Za-z_]\w*(?:\s*\.\s*[A-Za-z_]\w*)*)\s*\))");
                        smatch cm;
                        string wholeMatch = m[0].str();
                        if (regex_search(wholeMatch, cm, varCastRe)) fullType = stringToWstring(cm[1].str());
                    }
                    if (!fullType.empty() && fullType != L"var") varToType[name] = fullType;
                }
                if (!reject && !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                    localFields.insert(name);
                    fieldMap[name] = globalNG.getObfuscatedName(name);
                }
                s1 = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: field extraction regex failed (skipping)"), CLR_WARN); }

        // C# auto-properties and block-bodied properties are declarations too.
        // The old field scanner only accepted `;`/`=` endings, so it missed
        // `{ get; set; }` declarations. A same-spelled field elsewhere could
        // then cause the property declaration to be renamed while call sites
        // stayed unchanged (e.g. StarterContext.Module).
        if (lang == Lang::CSharp) {
            try {
                regex propertyRe(
                    R"(\b(?:(?:public|private|protected|internal|static|virtual|override|abstract|sealed|new|extern|unsafe|partial)\s+)*([A-Za-z_][\w\.<>\[\],\?]*\s*(?:\[\])?)\s+([A-Za-z_]\w*)\s*\{\s*(?:(?:public|private|protected|internal)\s+)?(?:get|set|init)\s*(?:;|\{[^{}]*\})\s*(?:(?:public|private|protected|internal)\s+)?(?:get|set|init)\s*(?:;|\{[^{}]*\})?\s*\})"
                );
                string::const_iterator ps = srcUtf8.cbegin();
                while (regex_search(ps, srcUtf8.cend(), m, propertyRe)) {
                    wstring typeFrag = stringToWstring(m[1]);
                    wstring name = stringToWstring(m[2]);
                    if (!name.empty() && !isReservedHere(name) && !preserveSet.count(name) &&
                        !isFrameworkMember(name) && !methodMap.count(name) &&
                        !classMap.count(name) && !fieldMap.count(name)) {
                        localFields.insert(name);
                        fieldMap[name] = globalNG.getObfuscatedName(name);
                        wstring fullType = trimTypeFragment(typeFrag);
                        if (!fullType.empty() && fullType != L"var") varToType[name] = fullType;
                    }
                    ps = m.suffix().first;
                }
            }
            catch (const regex_error&) {
                LogMessage(L"WARN: C# property extraction regex failed (skipping)", CLR_WARN);
            }
        }

        try {
            regex ctorInitRe(R"(\b([A-Za-z_]\w*)\s+(\w+)\s*\([^;(){}]{0,2048}\)\s*;)");
            string::const_iterator s1(srcUtf8.cbegin());
            while (regex_search(s1, srcUtf8.cend(), m, ctorInitRe)) {
                wstring baseType = stringToWstring(m[1]);
                wstring name = stringToWstring(m[2]);
                if (!name.empty() && localClasses.count(baseType) && !varToType.count(name)) {
                    varToType[name] = baseType;
                }
                s1 = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: ctor-init type extraction regex failed (skipping)"), CLR_WARN); }

        try {
            regex forRe(R"(\bfor\s*\(\s*(?:[A-Za-z_][\w:]{0,255}\s*[\*&]?\s*)+?(\w+)\s*=)");
            string::const_iterator s1(srcUtf8.cbegin());
            while (regex_search(s1, srcUtf8.cend(), m, forRe)) {
                wstring name = stringToWstring(m[1]);
                if (!isReservedHere(name) && !preserveSet.count(name) && !isFrameworkMember(name) &&
                    !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                    localFields.insert(name);
                    fieldMap[name] = globalNG.getObfuscatedName(name);
                }
                s1 = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: for-loop regex failed"), CLR_WARN); }

        try {
            if (lang == Lang::CSharp) {
                regex rangeRe(R"(\bforeach\s*\(\s*(var|[A-Za-z_][\w:<>\[\],\s]{0,512}?)\s+(\w+)\s+in\b)");
                string::const_iterator s1(srcUtf8.cbegin());
                while (regex_search(s1, srcUtf8.cend(), m, rangeRe)) {
                    wstring name = stringToWstring(m[2]);
                    wstring typeTxt = stringToWstring(m[1]);
                    if (!iequals(typeTxt, L"var")) {
                        wstring baseT = firstWordOf(typeTxt);
                        if (!baseT.empty() && !isStatementWord(baseT, lang)) {
                            wstring fullType = trimTypeFragment(typeTxt);
                            if (!fullType.empty()) varToType[name] = fullType;
                        }
                    }
                    if (!isReservedHere(name) && !preserveSet.count(name) && !isFrameworkMember(name) &&
                        !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                        localFields.insert(name);
                        fieldMap[name] = globalNG.getObfuscatedName(name);
                    }
                    s1 = m.suffix().first;
                }
                regex decomRe(R"(\bforeach\s*\(\s*(?:var|[A-Za-z_][\w:<>\[\],\s]{0,512}?)\s*\(([^()]*)\)\s+in\b)");
                string::const_iterator s2(srcUtf8.cbegin());
                while (regex_search(s2, srcUtf8.cend(), m, decomRe)) {
                    wstring inside = stringToWstring(m[1]);
                    size_t st = 0;
                    for (size_t i = 0; i <= inside.size(); i++) {
                        if (i != inside.size() && inside[i] != L',') continue;
                        wstring n = trimW(inside.substr(st, i - st));
                        st = i + 1;
                        while (!n.empty() && (n[0] == L'&' || n[0] == L'*' || iswspace(n[0]))) n.erase(0, 1);
                        if (n.empty() || isReservedHere(n) || isFrameworkMember(n)) continue;
                        if (methodMap.count(n) || classMap.count(n) || fieldMap.count(n)) continue;
                        localFields.insert(n);
                        fieldMap[n] = globalNG.getObfuscatedName(n);
                    }
                    s2 = m.suffix().first;
                }
            }
            else {
                regex rangeRe(R"(\bfor\s*\(\s*(?:auto|[A-Za-z_][\w:<>\*&]{0,255})\s*[&\*]?\s*(\w+)\s*:)");
                string::const_iterator s1(srcUtf8.cbegin());
                while (regex_search(s1, srcUtf8.cend(), m, rangeRe)) {
                    wstring name = stringToWstring(m[1]);
                    if (!isReservedHere(name) && !preserveSet.count(name) && !isFrameworkMember(name) &&
                        !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                        localFields.insert(name);
                        fieldMap[name] = globalNG.getObfuscatedName(name);
                    }
                    s1 = m.suffix().first;
                }
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: range-for regex failed"), CLR_WARN); }

        try {
            regex catchRe(R"(\bcatch\s*\(\s*[A-Za-z_][\w:<>]{0,255}\s*[&\*]?\s*(\w+)\s*\))");
            string::const_iterator s1(srcUtf8.cbegin());
            while (regex_search(s1, srcUtf8.cend(), m, catchRe)) {
                wstring name = stringToWstring(m[1]);
                if (!isReservedHere(name) && !preserveSet.count(name) && !isFrameworkMember(name) &&
                    !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                    localFields.insert(name);
                    fieldMap[name] = globalNG.getObfuscatedName(name);
                }
                s1 = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: catch regex failed"), CLR_WARN); }

        try {
            regex localVarRe(R"(\b(?:var|int|string|bool|double|float|long|short|byte|char|decimal|object|dynamic|auto|unsigned|size_t|wstring|std::string|std::wstring)\s+(\w+)\s*(?:=[^;\r\n]{0,4096})?;)");
            string::const_iterator s1(srcUtf8.cbegin());
            while (regex_search(s1, srcUtf8.cend(), m, localVarRe)) {
                wstring name = stringToWstring(m[1]);
                if (!isReservedHere(name) && !preserveSet.count(name) && !isFrameworkMember(name) &&
                    !methodMap.count(name) && !classMap.count(name) && !fieldMap.count(name)) {
                    localFields.insert(name);
                    fieldMap[name] = globalNG.getObfuscatedName(name);
                }
                s1 = m.suffix().first;
            }
        }
        catch (const regex_error&) { LogMessage(wstring(L"WARN: local-var regex failed"), CLR_WARN); }

        if (lang == Lang::Cpp) prescanAutoReturn(srcUtf8);
    }

    struct Token {
        wstring text;
        bool isWord = false;
        bool isStringLiteral = false;
        bool isComment = false;
    };

    vector<Token> tokenizeLineVB(const wstring& line) {
        vector<Token> tokens;
        size_t i = 0;
        while (i < line.length()) {
            if (line[i] == L'\'') {
                Token t; t.text = line.substr(i); t.isComment = true;
                tokens.push_back(t); break;
            }
            if (line[i] == L'"' || (line[i] == L'$' && i + 1 < line.length() && line[i + 1] == L'"')) {
                size_t start = i;
                bool isInterpolated = (line[i] == L'$');
                if (isInterpolated) i++;
                i++;
                while (i < line.length()) {
                    if (line[i] == L'"' && i + 1 < line.length() && line[i + 1] == L'"') i += 2;
                    else if (line[i] == L'"') { i++; break; }
                    else if (isInterpolated && line[i] == L'{' && (i + 1 >= line.length() || line[i + 1] != L'{')) {
                        if (i > start) {
                            Token t; t.text = line.substr(start, i - start); t.isStringLiteral = true;
                            tokens.push_back(t);
                        }
                        size_t exprStart = i;
                        int braceDepth = 1;
                        i++;
                        while (i < line.length() && braceDepth > 0) {
                            if (line[i] == L'{') braceDepth++;
                            else if (line[i] == L'}') braceDepth--;
                            i++;
                        }
                        wstring exprContent = line.substr(exprStart + 1, i - exprStart - 2);
                        vector<Token> exprTokens = tokenizeLineVB(exprContent);
                        Token openBrace; openBrace.text = L"{"; tokens.push_back(openBrace);
                        for (auto& et : exprTokens) tokens.push_back(et);
                        Token closeBrace; closeBrace.text = L"}"; tokens.push_back(closeBrace);
                        start = i;
                    }
                    else i++;
                }
                if (start < i) {
                    Token t; t.text = line.substr(start, i - start); t.isStringLiteral = true;
                    tokens.push_back(t);
                }
                continue;
            }
            if (iswspace(line[i])) {
                size_t start = i;
                while (i < line.length() && iswspace(line[i])) i++;
                Token t; t.text = line.substr(start, i - start);
                tokens.push_back(t); continue;
            }
            if (iswalnum(line[i]) || line[i] == L'_') {
                size_t start = i;
                while (i < line.length() && (iswalnum(line[i]) || line[i] == L'_')) i++;
                Token t; t.text = line.substr(start, i - start); t.isWord = true;
                tokens.push_back(t); continue;
            }
            Token t; t.text = wstring(1, line[i]);
            tokens.push_back(t); i++;
        }
        return tokens;
    }

    vector<Token> tokenizeLineCLike(const wstring& lineIn) {
        vector<Token> tokens;
        wstring line = lineIn;
        size_t i = 0;

        if (inRawString) {
            if (line.empty()) { return tokens; }
            size_t end = line.find(rawStringEndSeq);
            if (end == wstring::npos) {
                Token t; t.text = line; t.isStringLiteral = true;
                tokens.push_back(t); return tokens;
            }
            size_t endLen = rawStringEndSeq.length();
            Token t; t.text = line.substr(0, end + endLen); t.isStringLiteral = true;
            tokens.push_back(t);
            inRawString = false;
            rawStringEndSeq.clear();
            i = end + endLen;
        }

        if (inBlockComment) {
            size_t endPos = line.find(L"*/", i);
            if (endPos == wstring::npos) {
                Token t; t.text = line; t.isComment = true;
                tokens.push_back(t); return tokens;
            }
            else {
                Token t; t.text = line.substr(0, endPos + 2); t.isComment = true;
                tokens.push_back(t);
                inBlockComment = false;
                i = endPos + 2;
            }
        }
        while (i < line.length()) {
            if (line[i] == L'/' && i + 1 < line.length() && line[i + 1] == L'/') {
                Token t; t.text = line.substr(i); t.isComment = true;
                tokens.push_back(t); break;
            }
            if (line[i] == L'/' && i + 1 < line.length() && line[i + 1] == L'*') {
                size_t endPos = line.find(L"*/", i + 2);
                if (endPos == wstring::npos) {
                    Token t; t.text = line.substr(i); t.isComment = true;
                    tokens.push_back(t); inBlockComment = true; break;
                }
                else {
                    Token t; t.text = line.substr(i, endPos + 2 - i); t.isComment = true;
                    tokens.push_back(t);
                    i = endPos + 2; continue;
                }
            }
            if (lang == Lang::CSharp && line[i] == L'@' && i + 1 < line.length() && line[i + 1] == L'"') {
                size_t start = i;
                i += 2;
                while (i < line.length()) {
                    if (line[i] == L'"' && i + 1 < line.length() && line[i + 1] == L'"') i += 2;
                    else if (line[i] == L'"') { i++; break; }
                    else i++;
                }
                Token t; t.text = line.substr(start, i - start); t.isStringLiteral = true;
                tokens.push_back(t); continue;
            }
            if (lang == Lang::CSharp && line[i] == L'$' && i + 1 < line.length() &&
                (line[i + 1] == L'"' || (line[i + 1] == L'@' && i + 2 < line.length() && line[i + 2] == L'"'))) {
                bool verbatim = (line[i + 1] == L'@');
                size_t start = i;
                i += verbatim ? 3 : 2;
                while (i < line.length()) {
                    if (verbatim && line[i] == L'"' && i + 1 < line.length() && line[i + 1] == L'"') { i += 2; continue; }
                    if (!verbatim && line[i] == L'\\' && i + 1 < line.length()) { i += 2; continue; }
                    if (line[i] == L'"') { i++; break; }
                    if (line[i] == L'{' && i + 1 < line.length() && line[i + 1] == L'{') { i += 2; continue; }
                    if (line[i] == L'}' && i + 1 < line.length() && line[i + 1] == L'}') { i += 2; continue; }
                    if (line[i] == L'{') {
                        if (i > start) {
                            Token t; t.text = line.substr(start, i - start); t.isStringLiteral = true;
                            tokens.push_back(t);
                        }
                        size_t exprStart = i;
                        int depth = 1; i++;
                        while (i < line.length() && depth > 0) {
                            if (line[i] == L'{') depth++;
                            else if (line[i] == L'}') depth--;
                            if (depth > 0) i++;
                        }
                        size_t exprEnd = (i < line.length() && line[i] == L'}') ? i : line.length();
                        if (exprEnd <= exprStart + 1) { i++; start = i; continue; }
                        wstring exprContent = line.substr(exprStart + 1, exprEnd - (exprStart + 1));

                        Token openBrace; openBrace.text = L"{"; tokens.push_back(openBrace);
                        for (auto& et : tokenizeLineCLike(exprContent)) tokens.push_back(et);
                        if (i < line.length() && line[i] == L'}') i++;
                        Token closeBrace; closeBrace.text = L"}"; tokens.push_back(closeBrace);
                        start = i; continue;
                    }
                    i++;
                }
                if (start < i) {
                    Token t; t.text = line.substr(start, i - start); t.isStringLiteral = true;
                    tokens.push_back(t);
                }
                continue;
            }
            if (lang == Lang::Cpp && line[i] == L'R' && i + 1 < line.length() && line[i + 1] == L'"' &&
                (i == 0 || !(iswalnum(line[i - 1]) || line[i - 1] == L'_'))) {
                size_t delimStart = i + 2;
                size_t j = delimStart;
                bool validDelim = true;
                while (j < line.length() && line[j] != L'(') {
                    wchar_t c = line[j];
                    if (iswspace(c) || c == L')' || c == L'\\' || c == L'"' || (j - delimStart) >= 16) {
                        validDelim = false; break;
                    }
                    j++;
                }
                if (validDelim && j < line.length() && line[j] == L'(') {
                    wstring delim = line.substr(delimStart, j - delimStart);
                    wstring endSeq = L")" + delim + L"\"";
                    size_t endMarker = line.find(endSeq, j + 1);
                    size_t start = i;
                    if (endMarker == wstring::npos) {
                        Token t; t.text = line.substr(start); t.isStringLiteral = true;
                        tokens.push_back(t);
                        inRawString = true;
                        rawStringEndSeq = endSeq;
                        i = line.length();
                    }
                    else {
                        size_t endPos = endMarker + endSeq.length();
                        Token t; t.text = line.substr(start, endPos - start); t.isStringLiteral = true;
                        tokens.push_back(t); i = endPos;
                    }
                    continue;
                }
            }
            if (line[i] == L'"') {
                size_t start = i;
                i++;
                while (i < line.length()) {
                    if (line[i] == L'\\' && i + 1 < line.length()) { i += 2; continue; }
                    if (line[i] == L'"') { i++; break; }
                    i++;
                }
                Token t; t.text = line.substr(start, i - start); t.isStringLiteral = true;
                tokens.push_back(t); continue;
            }
            if (line[i] == L'\'') {
                bool isDigitSep = false;
                if (i > 0 && i + 1 < line.length()) {
                    wchar_t prev = line[i - 1];
                    wchar_t next = line[i + 1];
                    if ((iswdigit(prev) ||
                        (prev >= L'a' && prev <= L'f') ||
                        (prev >= L'A' && prev <= L'F')) &&
                        (iswalnum(next) || next == L'\'')) {
                        isDigitSep = true;
                    }
                }
                if (isDigitSep) { i++; continue; }

                size_t start = i;
                i++;
                while (i < line.length()) {
                    if (line[i] == L'\\' && i + 1 < line.length()) { i += 2; continue; }
                    if (line[i] == L'\'') { i++; break; }
                    i++;
                }
                Token t; t.text = line.substr(start, i - start); t.isStringLiteral = true;
                tokens.push_back(t); continue;
            }
            if (iswspace(line[i])) {
                size_t start = i;
                while (i < line.length() && iswspace(line[i])) i++;
                Token t; t.text = line.substr(start, i - start);
                tokens.push_back(t); continue;
            }
            if (iswalnum(line[i]) || line[i] == L'_') {
                size_t start = i;
                while (i < line.length() && (iswalnum(line[i]) || line[i] == L'_')) i++;
                Token t; t.text = line.substr(start, i - start); t.isWord = true;
                tokens.push_back(t); continue;
            }
            if ((line[i] == L'-' && i + 1 < line.length() && line[i + 1] == L'>') ||
                (line[i] == L':' && i + 1 < line.length() && line[i + 1] == L':')) {
                Token t; t.text = line.substr(i, 2);
                tokens.push_back(t); i += 2; continue;
            }
            Token t; t.text = wstring(1, line[i]);
            tokens.push_back(t); i++;
        }
        return tokens;
    }

    wstring processLine(const wstring& line) {
        if (lang == Lang::VB) return processLineVB(line);
        return processLineCLike(line);
    }

    static wstring findPrevMeaningful(const vector<Token>& tokens, size_t i) {
        for (int j = (int)i - 1; j >= 0; j--)
            if (!tokens[j].text.empty() && !iswspace(tokens[j].text[0])) return tokens[j].text;
        return L"";
    }

    static wstring findNextMeaningful(const vector<Token>& tokens, size_t i) {
        for (size_t j = i + 1; j < tokens.size(); j++)
            if (!tokens[j].text.empty() && !iswspace(tokens[j].text[0])) return tokens[j].text;
        return L"";
    }

    static int findPrevMeaningfulIndex(const vector<Token>& tokens, size_t i) {
        for (int j = (int)i - 1; j >= 0; j--)
            if (!tokens[j].text.empty() && !iswspace(tokens[j].text[0])) return j;
        return -1;
    }

    bool isMethodReferenceContext(const vector<Token>& tokens, size_t currentIdx) {
        for (int j = (int)currentIdx - 1; j >= 0; --j) {
            if (tokens[j].text.empty() || iswspace(tokens[j].text[0])) continue;
            const wstring& txt = tokens[j].text;
            if (iequals(txt, L"Me") || iequals(txt, L"MyBase") || iequals(txt, L"MyClass") || txt == L".") continue;
            if (iequals(txt, L"AddressOf") || iequals(txt, L"RemoveHandler")) return true;
            break;
        }
        return false;
    }

    wstring processLineVB(const wstring& line) {
        vector<Token> tokens = tokenizeLineVB(line);
        wstringstream result;
        for (size_t i = 0; i < tokens.size(); i++) {
            const Token& tok = tokens[i];

            if (!tok.isWord) { result << tok.text; continue; }
            wstring token = tok.text;
            wstring prevToken = findPrevMeaningful(tokens, i);
            wstring nextToken = findNextMeaningful(tokens, i);
            wstring prevPrevToken;
            {
                bool foundFirst = false;
                for (int j = (int)i - 1; j >= 0; j--) {
                    if (!tokens[j].text.empty() && !iswspace(tokens[j].text[0])) {
                        if (!foundFirst) foundFirst = true;
                        else { prevPrevToken = tokens[j].text; break; }
                    }
                }
            }
            bool isLocalClass = localClasses.count(token) != 0;
            bool isLocalMethod = localMethods.count(token) != 0;
            bool isLocalField = localFields.count(token) != 0;
            if (prevToken == L".") {
                if (skipExternalMembers) {
                    wstring classToken;
                    int bracketDepth = 0;
                    for (int j = (int)i - 2; j >= 0; j--) {
                        if (tokens[j].text.empty() || iswspace(tokens[j].text[0])) continue;
                        if (tokens[j].text == L")") bracketDepth++;
                        else if (tokens[j].text == L"(") { bracketDepth--; if (bracketDepth < 0) break; }
                        else if (bracketDepth == 0) { classToken = tokens[j].text; break; }
                    }
                    bool isLocalContext = iequals(classToken, L"Me") || iequals(classToken, L"MyBase") ||
                        iequals(classToken, L"MyClass") || localClasses.count(classToken) != 0;
                    if (!isLocalContext) { result << token; continue; }
                }
                if (isMethodReferenceContext(tokens, i) && methodMap.count(token) && isLocalMethod) result << methodMap[token];
                else if (fieldMap.count(token) && isLocalField) result << fieldMap[token];
                else result << token;
                continue;
            }
            if (iequals(prevToken, L"As") || iequals(prevToken, L"Of")) {
                if (!isLocalClass) { result << token; continue; }
            }
            if (iequals(prevToken, L"New")) {
                if (!isLocalClass) { result << token; continue; }
            }
            if (nextToken == L"(") {
                if (isLocalMethod && methodMap.count(token)) { result << methodMap[token]; continue; }
                if (isLocalField && fieldMap.count(token)) { result << fieldMap[token]; continue; }
                result << token; continue;
            }
            if ((iequals(prevToken, L"Dim") || iequals(prevToken, L"Private") || iequals(prevToken, L"Public") ||
                iequals(prevToken, L"Friend") || iequals(prevToken, L"Protected") || iequals(prevToken, L"Static") ||
                iequals(prevToken, L"ReadOnly") || iequals(prevToken, L"Shared") || iequals(prevToken, L"WithEvents") ||
                iequals(prevToken, L"Const")) && nextToken != L"(") {
                if (fieldMap.count(token)) { result << fieldMap[token]; continue; }
            }
            if (iequals(prevToken, L"Each") && iequals(prevPrevToken, L"For")) {
                if (fieldMap.count(token)) { result << fieldMap[token]; continue; }
            }
            if (iequals(prevToken, L"For") && iequals(nextToken, L"As")) {
                if (fieldMap.count(token)) { result << fieldMap[token]; continue; }
            }
            if (iequals(prevToken, L"Catch")) {
                if (fieldMap.count(token)) { result << fieldMap[token]; continue; }
            }
            if ((iequals(prevToken, L"Sub") || iequals(prevToken, L"Function")) && nextToken == L")") {
                if (fieldMap.count(token)) { result << fieldMap[token]; continue; }
            }
            if (prevToken == L"(" || prevToken == L",") {
                bool inLambdaDecl = false;
                for (int j = (int)i - 1; j >= 0; j--) {
                    if (iequals(tokens[j].text, L"Sub") || iequals(tokens[j].text, L"Function") || iequals(tokens[j].text, L"AddressOf")) { inLambdaDecl = true; break; }
                    if (tokens[j].text == L")" || iequals(tokens[j].text, L"End") || iequals(tokens[j].text, L"Then") || iequals(tokens[j].text, L"Else")) break;
                }
                if (inLambdaDecl && fieldMap.count(token)) { result << fieldMap[token]; continue; }
            }
            if (iequals(prevToken, L"Handles")) {
                if (fieldMap.count(token) && localFields.count(token)) result << fieldMap[token];
                else result << token;
                continue;
            }
            if (iequals(prevToken, L"AddressOf")) {
                if (methodMap.count(token) && isLocalMethod) result << methodMap[token];
                else result << token;
                continue;
            }
            if (iequals(prevToken, L"GetType") || iequals(prevToken, L"TypeOf")) {
                if (isLocalField && fieldMap.count(token)) { result << fieldMap[token]; continue; }
                if (!isLocalClass) { result << token; continue; }
            }
            if (classMap.count(token)) result << classMap[token];
            else if (methodMap.count(token)) result << methodMap[token];
            else if (fieldMap.count(token)) result << fieldMap[token];
            else result << token;
        }
        return result.str();
    }

    wstring processLineCLike(const wstring& line) {
        vector<Token> tokens = tokenizeLineCLike(line);
        wstringstream result;
        for (size_t i = 0; i < tokens.size(); i++) {
            const Token& tok = tokens[i];

            // C# attribute syntax is metadata, not an ordinary identifier use.
            // Never rename attribute type names, named attribute arguments, or
            // expressions inside the attribute list. The state survives lines.
            if (lang == Lang::CSharp) {
                if (!inCSharpAttribute && tok.text == L"[") {
                    const wstring beforeBracket = findPrevMeaningful(tokens, i);
                    const bool attributeStart = beforeBracket.empty() ||
                        beforeBracket == L"]" || beforeBracket == L";" ||
                        beforeBracket == L"}";
                    if (attributeStart) {
                        inCSharpAttribute = true;
                        csharpAttributeDepth = 1;
                        result << tok.text;
                        continue;
                    }
                }
                else if (inCSharpAttribute) {
                    if (tok.text == L"[") ++csharpAttributeDepth;
                    else if (tok.text == L"]" && --csharpAttributeDepth <= 0) {
                        inCSharpAttribute = false;
                        csharpAttributeDepth = 0;
                    }
                    result << tok.text;
                    continue;
                }
            }
            if (!tok.isWord) {
                if (tok.text == L"(") {
                    int pj = findPrevMeaningfulIndex(tokens, i);
                    callTargetStack.push_back(pj >= 0 ? tokens[pj].text : L"");
                }
                else if (tok.text == L")") {
                    if (!callTargetStack.empty()) callTargetStack.pop_back();
                }
                result << tok.text;
                continue;
            }
            wstring token = tok.text;
            wstring prevToken = findPrevMeaningful(tokens, i);
            wstring nextToken = findNextMeaningful(tokens, i);

            // These C# contextual pattern keywords must never be renamed, even if
            // a same-spelled identifier was discovered elsewhere in the solution.
            if (lang == Lang::CSharp &&
                (token == L"not" || token == L"and" || token == L"or")) {
                result << token;
                continue;
            }
            // Name-only maps can collide with dependency API names. Always preserve
            // known external types and API members at the rewrite point as a final
            // safety barrier, not only during declaration discovery.
            if (lang == Lang::CSharp &&
                (CSHARP_EXTERNAL_TYPES.count(token) ||
                    CSHARP_EXTERNAL_MEMBERS.count(token))) {
                result << token;
                continue;
            }

            if (iequals(prevToken, L"operator")) { result << token; continue; }
            if (iequals(prevToken, L"goto")) { result << token; continue; }
            if (preservedMacroParams.count(token) ||
                preservedLabels.count(token) ||
                preservedOperators.count(token) ||
                preservedNamespaces.count(token) ||
                preservedTypedefs.count(token) ||
                preservedTemplateParams.count(token) ||
                preservedAttributes.count(token) ||
                preservedConcepts.count(token)) {
                result << token; continue;
            }
            if (nextToken == L":" && preservedLabels.count(token)) { result << token; continue; }
            if (iequals(prevToken, L"namespace") || iequals(prevToken, L"concept") ||
                iequals(prevToken, L"typename")) {
                result << token; continue;
            }

            if (lang == Lang::CSharp && nextToken == L":" &&
                (prevToken == L"(" || prevToken == L"," || prevToken == L"[")) {
                // A callable can be local even when its *name* is deliberately
                // preserved (for example, public declarations may be excluded).
                // Testing methodMap/classMap here incorrectly leaves named
                // argument labels unchanged while registerParamNames has already
                // renamed the corresponding parameter declaration.
                const wstring callTarget = callTargetStack.empty()
                    ? L"" : callTargetStack.back();
                const auto paramsIt = callableParamNames.find(callTarget);
                const bool isKnownLocalCallable =
                    paramsIt != callableParamNames.end();

                if (isKnownLocalCallable &&
                    paramsIt->second.count(token) && fieldMap.count(token)) {
                    result << fieldMap[token];
                    continue;
                }
                result << token;
                continue;
            }

            if (prevToken == L"." || prevToken == L"->" || prevToken == L"::") {
                if (isFrameworkMember(token)) { result << token; continue; }

                if (prevToken == L"::") {
                    if (methodMap.count(token) && localMethods.count(token)) { result << methodMap[token]; continue; }
                    if (classMap.count(token) && localClasses.count(token)) { result << classMap[token]; continue; }
                    result << token; continue;
                }

                if (nextToken == L"(") {
                    if (methodMap.count(token) && localMethods.count(token)) { result << methodMap[token]; continue; }
                    if (classMap.count(token) && localClasses.count(token)) { result << classMap[token]; continue; }
                    result << token; continue;
                }

                if (isFrameworkMember(token)) { result << token; continue; }

                int dotIdx = findPrevMeaningfulIndex(tokens, i);
                int objIdx = dotIdx >= 0 ? findPrevMeaningfulIndex(tokens, (size_t)dotIdx) : -1;
                wstring objToken = objIdx >= 0 ? tokens[objIdx].text : L"";

                bool receiverIsThis =
                    iequals(objToken, L"this") ||
                    iequals(objToken, L"Me") ||
                    iequals(objToken, L"MyBase") ||
                    iequals(objToken, L"MyClass");

                bool receiverIsLocalClassTyped = false;
                bool receiverHasExternalType = false;
                {
                    auto vt = varToType.find(objToken);
                    if (vt != varToType.end()) {
                        wstring bare = vt->second;
                        // Normalize source-level type spellings before matching:
                        // global::A.B.Type, A.B.Type?, Type[], and Type<...>.
                        if (bare.rfind(L"global::", 0) == 0) bare.erase(0, 8);
                        size_t generic = bare.find(L'<');
                        if (generic != wstring::npos) bare.erase(generic);
                        while (!bare.empty() &&
                            (bare.back() == L'?' || bare.back() == L']' ||
                                bare.back() == L'[' || iswspace(bare.back())))
                            bare.pop_back();
                        size_t pos = bare.find_last_of(L".:");
                        if (pos != wstring::npos) bare = bare.substr(pos + 1);
                        if (localClasses.count(bare)) {
                            receiverIsLocalClassTyped = true;
                        }
                        else {
                            // A source file can already contain the replacement
                            // spelling when projects are processed incrementally,
                            // or when a receiver type was inferred from a renamed
                            // declaration in a sibling file. Recognize both sides
                            // of the class map before classifying it as external.
                            bool isMappedProjectType = false;
                            for (const auto& mappedType : classMap) {
                                if (mappedType.second == bare) {
                                    isMappedProjectType = true;
                                    break;
                                }
                            }
                            if (isMappedProjectType) receiverIsLocalClassTyped = true;
                            else if (!bare.empty()) receiverHasExternalType = true;
                        }
                    }
                }

                // First consume the file-scoped advanced binding. An exact
                // binding is stronger evidence than the legacy receiver-type
                // heuristic, so it must be checked BEFORE that heuristic can
                // classify an aliased/qualified project type as external.
                bool explicitMemberBindingResolved = false;
                if (!receiverIsThis) {
                    for (const auto& binding : crossProjectMemberBindings) {
                        if (binding.receiverName == objToken &&
                            binding.originalMember == token &&
                            !binding.replacementMember.empty()) {
                            result << binding.replacementMember;
                            explicitMemberBindingResolved = true;
                            CrossProjectTrace(L"REWRITE SUCCESS: receiver=" + binding.receiverName + L"; member=" + binding.originalMember + L" -> " + binding.replacementMember + L"; file=" + binding.referenceFile);
                            break;
                        }
                    }
                }
                if (explicitMemberBindingResolved) continue;

                // A known dependency receiver always wins over a same-spelled
                // project member when no exact project binding exists.
                if (!receiverIsThis && receiverHasExternalType) { result << token; continue; }
                // Resolve a qualified member against the receiver's declared
                // class before consulting the legacy name-only map. This is the
                // critical class -> member binding for cross-project references:
                // `ObfuscationSettings _settings; _settings.RandomStrings`.
                if (!receiverIsThis) {
                    auto receiverType = varToType.find(objToken);
                    if (receiverType != varToType.end()) {
                        wstring ownerType = receiverType->second;
                        if (ownerType.rfind(L"global::", 0) == 0) ownerType.erase(0, 8);
                        size_t genericAt = ownerType.find(L'<');
                        if (genericAt != wstring::npos) ownerType.erase(genericAt);
                        while (!ownerType.empty() && (ownerType.back() == L'?' ||
                            ownerType.back() == L']' || ownerType.back() == L'[' || iswspace(ownerType.back())))
                            ownerType.pop_back();
                        size_t nsAt = ownerType.find_last_of(L".:");
                        wstring shortOwner = nsAt == wstring::npos ? ownerType : ownerType.substr(nsAt + 1);
                        auto ownerMembers = classMemberMap.find(ownerType);
                        if (ownerMembers == classMemberMap.end()) ownerMembers = classMemberMap.find(shortOwner);
                        if (ownerMembers != classMemberMap.end()) {
                            auto member = ownerMembers->second.find(token);
                            if (member != ownerMembers->second.end()) {
                                result << member->second;
                                continue;
                            }
                        }
                    }
                }

                // Legacy fallback for receivers whose type could not be resolved.
                // It remains guarded by the existing external-type check.
                if (!receiverIsThis && !receiverIsLocalClassTyped &&
                    crossProjectFields.count(token) && fieldMap.count(token)) {
                    result << fieldMap[token];
                    continue;
                }

                bool tokenIsLocalClass = localClasses.count(token) != 0;

                if (receiverIsThis) {
                    if (fieldMap.count(token) &&
                        (localFields.count(token) || crossProjectFields.count(token))) {
                        result << fieldMap[token]; continue;
                    }
                    if (methodMap.count(token) && localMethods.count(token)) { result << methodMap[token]; continue; }
                    result << token; continue;
                }
                if (receiverIsLocalClassTyped) {
                    // For a typed project receiver, only the declaring-class
                    // lookup above is authoritative. Do not fall back to a
                    // same-spelled member declared by some unrelated project type.
                    if (methodMap.count(token) && localMethods.count(token)) { result << methodMap[token]; continue; }
                    result << token; continue;
                }

                if (tokenIsLocalClass && classMap.count(token)) { result << classMap[token]; continue; }

                result << token; continue;
            }

            if (nextToken == L"(") {
                if (methodMap.count(token) && localMethods.count(token)) { result << methodMap[token]; continue; }
                if (classMap.count(token) && localClasses.count(token)) { result << classMap[token]; continue; }
                if (fieldMap.count(token) && localFields.count(token)) { result << fieldMap[token]; continue; }
                result << token; continue;
            }

            if (classMap.count(token) && localClasses.count(token)) result << classMap[token];
            else if (methodMap.count(token) && localMethods.count(token)) result << methodMap[token];
            else if (fieldMap.count(token) && localFields.count(token)) result << fieldMap[token];
            else result << token;
        }
        return result.str();
    }
};

// ============================================================================
// FILESYSTEM HELPERS
// ============================================================================
static wstring getExeDir() {
    wchar_t buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len == 0 || len == MAX_PATH) return L"";
    wstring p(buf, len);
    size_t slash = p.find_last_of(L"\\/");
    return (slash == wstring::npos) ? L"" : p.substr(0, slash + 1);
}

static bool fileExistsW(const wstring& path) {
    DWORD a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool ensureDir(const wstring& path) {
    DWORD a = GetFileAttributesW(path.c_str());
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) return true;
    return CreateDirectoryW(path.c_str(), nullptr) != 0 || GetLastError() == ERROR_ALREADY_EXISTS;
}

static wstring getElementsDir() {
    wstring dir = getExeDir();
    if (dir.empty()) return L"";
    wstring elem = dir + L"elements\\";
    ensureDir(elem);
    return elem;
}

// ============================================================================
// RUN LOGGING
// ============================================================================
static wstring g_lastRunLogFolder;

static wstring getLogsDir() {
    wstring dir = getExeDir();
    if (dir.empty()) return L"";
    wstring logs = dir + L"logs\\";
    ensureDir(logs);
    return logs;
}

static wstring timestampFolderName() {
    SYSTEMTIME st; GetLocalTime(&st);
    wchar_t buf[64];
    swprintf_s(buf, L"%04d-%02d-%02d_%02d-%02d-%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return wstring(buf);
}

static void writeTextFileUtf8(const wstring& path, const wstring& content) {
    ofstream f(path.c_str(), ios::binary);
    if (!f) return;
    f << wstringToString(content);
}

static wstring baseNameOf(const wstring& path) {
    size_t sl = path.find_last_of(L"\\/");
    return (sl == wstring::npos) ? path : path.substr(sl + 1);
}

struct RunLogInfo {
    wstring sourcePath;
    wstring outputPath;
    Lang lang = Lang::VB;
    bool success = false;
    wstring errorMsg;
    vector<pair<wstring, bool>> checkboxStates;
    wstring deadCodeCountSel;
    bool stringEncryptionDone = false;
    vector<pair<wstring, wstring>> stringPairs;

    bool xamlPairAttempted = false;
    bool xamlPairSucceeded = false;
    wstring xamlPairError;
    wstring xamlOutputPath;
    wstring xamlVerificationReport;
};

static bool g_projectMode = false;

void WriteRunLogs(const RunLogInfo& info) {
    wstring logsDir = getLogsDir();
    if (logsDir.empty()) return;
    wstring folder = logsDir + timestampFolderName() + L"\\";
    if (!ensureDir(folder)) return;
    g_lastRunLogFolder = folder;

    {
        wstringstream s;
        SYSTEMTIME st; GetLocalTime(&st);
        wchar_t ts[64]; swprintf_s(ts, L"%04d-%02d-%02d_%02d-%02d-%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        s << L"=== General Obfuscation Log ===\r\n";
        s << L"Timestamp: " << ts << L"\r\n";
        s << L"Source file: " << info.sourcePath << L"\r\n";
        if (info.success) s << L"Output file: " << info.outputPath << L"\r\n";
        s << L"Language: " << langName(info.lang) << L"\r\n";
        s << L"\r\n--- Options ---\r\n";

        bool deadCodeOn = false;
        for (auto& c : info.checkboxStates)
            if (c.second) {
                s << c.first << L": yes\r\n";
                if (c.first == L"Dead code injection") deadCodeOn = true;
            }
        if (deadCodeOn && !info.deadCodeCountSel.empty())
            s << L"Dead code amount: " << info.deadCodeCountSel << L"\r\n";
        if (info.stringEncryptionDone)
            s << L"Strings encrypted: " << to_wstring(info.stringPairs.size()) << L"\r\n";

        if (info.xamlPairAttempted) {
            s << L"\r\n--- XAML pairing ---\r\n";
            s << L"Result: " << (info.xamlPairSucceeded ? L"success" : L"FAILED") << L"\r\n";
            if (!info.xamlPairError.empty()) s << L"Error: " << info.xamlPairError << L"\r\n";
            if (!info.xamlOutputPath.empty()) s << L"Rewritten XAML: " << info.xamlOutputPath << L"\r\n";
            if (!info.xamlVerificationReport.empty()) s << L"Handlers:\r\n" << info.xamlVerificationReport;
        }

        writeTextFileUtf8(folder + L"general_logs.txt", s.str());
    }

    // Standalone-file runs retain their convenience source/output snapshots.
    // Project runs must keep every project file exclusively in the single _OBF tree.
    if (!g_projectMode) {
        if (fileExistsW(info.sourcePath))
            CopyFileW(info.sourcePath.c_str(), (folder + L"source_" + baseNameOf(info.sourcePath)).c_str(), FALSE);
        if (info.success && fileExistsW(info.outputPath))
            CopyFileW(info.outputPath.c_str(), (folder + L"obfuscated_" + baseNameOf(info.outputPath)).c_str(), FALSE);
    }

    if (info.stringEncryptionDone && !info.stringPairs.empty()) {
        wstringstream enc, orig, dec;
        for (size_t i = 0; i < info.stringPairs.size(); i++) {
            enc << L"[" << (i + 1) << L"] " << info.stringPairs[i].second << L"\r\n";
            orig << L"[" << (i + 1) << L"] " << info.stringPairs[i].first << L"\r\n";
            dec << L"[" << (i + 1) << L"] " << info.stringPairs[i].first << L"\r\n";
        }
        writeTextFileUtf8(folder + L"strings_encrypted.txt", enc.str());
        writeTextFileUtf8(folder + L"strings_original.txt", orig.str());
        writeTextFileUtf8(folder + L"decrypted_strings.txt", dec.str());
    }
}

static void loadFlatSymbolFile(const wstring& fullPath, set<wstring>& out) {
    std::ifstream f(fullPath, std::ios::binary);
    if (!f.is_open()) return;
    std::string lineUtf8;
    bool first = true;
    while (std::getline(f, lineUtf8)) {
        if (first) {
            first = false;
            if (lineUtf8.size() >= 3 &&
                (unsigned char)lineUtf8[0] == 0xEF &&
                (unsigned char)lineUtf8[1] == 0xBB &&
                (unsigned char)lineUtf8[2] == 0xBF) {
                lineUtf8.erase(0, 3);
            }
        }
        while (!lineUtf8.empty() && (lineUtf8.back() == '\r' || lineUtf8.back() == '\r\n'))
            lineUtf8.pop_back();
        size_t s = lineUtf8.find_first_not_of(" \t");
        if (s == string::npos) continue;
        lineUtf8 = lineUtf8.substr(s);
        if (lineUtf8.empty() || lineUtf8[0] == '#') continue;
        out.insert(stringToWstring(lineUtf8));
    }
}

static bool endsWithW(const wstring& s, const wstring& suffix) {
    return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}

static bool extractResourceById(int id, const wstring& dest) {
    if (fileExistsW(dest)) {
        WIN32_FILE_ATTRIBUTE_DATA fad;
        if (GetFileAttributesExW(dest.c_str(), GetFileExInfoStandard, &fad)) {
            LARGE_INTEGER sz; sz.HighPart = fad.nFileSizeHigh; sz.LowPart = fad.nFileSizeLow;
            if (sz.QuadPart > 0) return true;
        }
    }
    HMODULE m = GetModuleHandleW(nullptr);
    HRSRC hr = FindResourceW(m, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!hr) return false;
    DWORD sz = SizeofResource(m, hr);
    if (sz == 0) return false;
    HGLOBAL hg = LoadResource(m, hr);
    if (!hg) return false;
    const void* pd = LockResource(hg);
    if (!pd) return false;
    std::ofstream f(wstringToString(dest), std::ios::binary);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(pd), sz);
    return f.good();
}

static int extractAllEmbeddedElements() {
    wstring dir = getElementsDir();
    if (dir.empty()) return 0;
    int n = 0;
    if (extractResourceById(RES_WIN32_EXPORTS, dir + kElemWin32Exports))  n++;
    if (extractResourceById(RES_WIN32_LIBS, dir + kElemWin32Libs))     n++;
    if (extractResourceById(RES_STL_HEADERS, dir + kElemStlHeaders))    n++;
    if (extractResourceById(RES_NET_ASSEMBLIES, dir + kElemNetAssemblies)) n++;
    if (extractResourceById(RES_MANIFEST, dir + kElemManifest))      n++;
    return n;
}

static void loadSymbolsFromElements() {
    g_generatedWin32Symbols.clear();
    g_generatedThirdPartySymbols.clear();
    g_generatedHeaderOnlySymbols.clear();
    g_generatedNetSymbols.clear();

    wstring dir = getElementsDir();
    if (dir.empty()) return;

    loadFlatSymbolFile(dir + kElemWin32Exports, g_generatedWin32Symbols);
    loadFlatSymbolFile(dir + kElemWin32Libs, g_generatedWin32Symbols);
    loadFlatSymbolFile(dir + kElemStlHeaders, g_generatedHeaderOnlySymbols);
    loadFlatSymbolFile(dir + kElemNetAssemblies, g_generatedNetSymbols);
}

static bool symbolsFolderHasFiles() {
    wstring dir = getElementsDir();
    if (dir.empty()) return false;
    wstring pattern = dir + L"*";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) { found = true; break; }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return found;
}

// ============================================================================
// FIX 1: "already obfuscated" guard helper.
// ============================================================================
// Refuses to re-obfuscate output that has already been run through the tool
// at least once. A second pass is not just wasteful: it rewrites the .xaml
// side against the *original* names while the .cs side has already lost
// them, which is exactly how a broken (OnMouseLeftButtonDown-style) pair
// gets produced. Better to abort up front than to emit a broken result.
static bool LooksAlreadyObfuscated(const wstring& src) {
    try {
        static const wregex i1llRe(LR"(\b[IlL1]{16,}\b)");
        static const wregex o0oRe(LR"(\b[Oo0]{16,}\b)");
        static const wregex vwvRe(LR"(\b[vw]{16,}\b)");
        int hits = 0;
        for (wsregex_iterator it(src.begin(), src.end(), i1llRe), end; it != end; ++it) hits++;
        for (wsregex_iterator it(src.begin(), src.end(), o0oRe), end; it != end; ++it) hits++;
        for (wsregex_iterator it(src.begin(), src.end(), vwvRe), end; it != end; ++it) hits++;
        return hits >= 8;
    }
    catch (const regex_error&) { return false; }
}

// ============================================================================
// SYMBOL-SOURCE ALERT TOAST
// ============================================================================
namespace SymbolToast {
    using namespace Gdiplus;

    const int CardW = 400, CardH = 96, M = 22, Radius = 18, ScreenPad = 18;
    const double InMs = 1100, OutMs = 480, LifeMs = 5000, TypeDelay = 220, CharMs = 20;

    const wchar_t* kClassName = L"ObfuscatorSymbolToast";

    struct State {
        HWND hwnd = nullptr;
        UINT_PTR timerId = 0;
        wstring title = L"OBFUSCATOR // SYMBOLS";
        wstring message;
        ULONGLONG startTick = 0;
        bool closing = false;
    };
    static State g_state;

    inline double clamp01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }
    inline Color withAlpha(const Color& c, int a) {
        if (a < 0) a = 0; if (a > 255) a = 255;
        return Color((BYTE)a, c.GetR(), c.GetG(), c.GetB());
    }
    inline double spring(double p) {
        p = clamp01(p);
        double s = 1.0 - pow(1.0 - p, 3.0);
        return s + 0.06 * sin(p * 6.2831853) * (1.0 - p);
    }
    inline double inBack(double p, double s) {
        p = clamp01(p);
        return p * p * ((s + 1.0) * p - s);
    }

    static GraphicsPath* roundRect(const RectF& r, float rad) {
        GraphicsPath* p = new GraphicsPath();
        float d = rad * 2.0f;
        if (d > r.Width) d = r.Width;
        if (d > r.Height) d = r.Height;
        p->AddArc(r.X, r.Y, d, d, 180, 90);
        p->AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
        p->AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
        p->AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
        p->CloseFigure();
        return p;
    }

    static const Color kAccent(255, 120, 255, 140);
    static const Color kAccentDark(255, 0, 160, 60);
    static const Color kTitle(255, 60, 170, 90);
    static const Color kBodyTop(244, 8, 52, 26);
    static const Color kBodyBottom(244, 3, 26, 13);

    static void drawIcon(Graphics& g, float cx, float cy, double pulse) {
        PointF tri[3] = { PointF(cx, cy - 15), PointF(cx - 16, cy + 13), PointF(cx + 16, cy + 13) };
        for (int i = 4; i >= 1; i--) {
            Pen pen(withAlpha(kAccent, (int)(9 + 6 * pulse)), (REAL)(i * 3));
            pen.SetLineJoin(LineJoinRound);
            g.DrawPolygon(&pen, tri, 3);
        }
        SolidBrush fillB(withAlpha(kAccent, 38));
        g.FillPolygon(&fillB, tri, 3);
        Pen outline(kAccent, 2.2f);
        outline.SetLineJoin(LineJoinRound);
        g.DrawPolygon(&outline, tri, 3);
    }

    static void drawFrame(Graphics& g, double t, const wstring& title, const wstring& message, double lifeMs) {
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAlias);

        RectF card((REAL)M, (REAL)M, (REAL)CardW, (REAL)CardH);
        double pulse = 0.5 + 0.5 * sin(t / 420.0);

        for (int i = M; i >= 1; i--) {
            int a = (int)(46.0 * pow(1.0 - i / (double)(M + 1), 1.7));
            RectF r(card.X - i, card.Y - i + 4, card.Width + 2 * i, card.Height + 2 * i);
            GraphicsPath* p = roundRect(r, (float)(Radius + i));
            SolidBrush b(Color(a, 0, 18, 6));
            g.FillPath(&b, p);
            delete p;
        }

        GraphicsPath* cardPath = roundRect(card, (float)Radius);

        for (int i = 3; i >= 1; i--) {
            Pen pen(withAlpha(kAccent, (int)(7 + 5 * pulse)), (REAL)(i * 3));
            g.DrawPath(&pen, cardPath);
        }

        LinearGradientBrush body(card, kBodyTop, kBodyBottom, LinearGradientModeVertical);
        g.FillPath(&body, cardPath);

        RectF sheen(card.X + 1, card.Y + 1, card.Width - 2, card.Height * 0.5f);
        GraphicsPath* sp = roundRect(sheen, (float)Radius - 1);
        LinearGradientBrush sheenBrush(sheen, Color(30, 255, 255, 255), Color(0, 255, 255, 255), LinearGradientModeVertical);
        g.FillPath(&sheenBrush, sp);
        delete sp;

        drawIcon(g, card.X + 40, card.Y + card.Height / 2.0f - 3, pulse);

        float tx = card.X + 74;
        FontFamily ff(L"Consolas");
        Font titleFont(&ff, 8.0f, FontStyleBold, UnitPoint);
        SolidBrush titleB(withAlpha(kTitle, 230));
        g.DrawString(title.c_str(), -1, &titleFont, PointF(tx, card.Y + 12), &titleB);

        int n = (int)std::max(0.0, std::min((double)message.size(), (t - TypeDelay) / CharMs));
        bool typing = n < (int)message.size();
        wstring shown = message.substr(0, n) + ((typing || ((int)(t / 420) % 2 == 0)) ? L"_" : L" ");
        RectF textRect(tx, card.Y + 30, card.Width - 74 - 20, card.Height - 30 - 18);
        StringFormat sf;
        sf.SetTrimming(StringTrimmingEllipsisWord);
        Font msgFont(&ff, 10.5f, FontStyleBold, UnitPoint);
        SolidBrush msgB(kAccent);
        g.DrawString(shown.c_str(), -1, &msgFont, textRect, &sf, &msgB);

        float remain = (float)clamp01(1.0 - t / lifeMs);
        RectF track(tx, card.Y + card.Height - 11, card.Width - 74 - 20, 3);
        GraphicsPath* tp = roundRect(track, 1.5f);
        SolidBrush trackB(withAlpha(kAccent, 28));
        g.FillPath(&trackB, tp);
        delete tp;
        if (remain > 0.01f) {
            RectF fill(track.X, track.Y, std::max(3.0f, track.Width * remain), track.Height);
            GraphicsPath* fp = roundRect(fill, 1.5f);
            LinearGradientBrush fillBrush(track, kAccentDark, kAccent, LinearGradientModeHorizontal);
            g.FillPath(&fillBrush, fp);
            delete fp;
        }

        Pen rim(withAlpha(kAccent, (int)(70 + 50 * pulse)), 1.4f);
        g.DrawPath(&rim, cardPath);

        RectF innerR(card.X + 1.8f, card.Y + 1.8f, card.Width - 3.6f, card.Height - 3.6f);
        GraphicsPath* inner = roundRect(innerR, (float)Radius - 2);
        Pen innerPen(Color(22, 255, 255, 255), 1.0f);
        g.DrawPath(&innerPen, inner);
        delete inner;

        delete cardPath;
    }

    static void push(HWND hwnd, int bmpW, int bmpH, double t, const wstring& title,
        const wstring& message, double lifeMs, int x, int y, BYTE alpha) {
        Bitmap bmp(bmpW, bmpH, PixelFormat32bppPARGB);
        {
            Graphics g(&bmp);
            g.Clear(Color(0, 0, 0, 0));
            drawFrame(g, t, title, message, lifeMs);
        }

        HDC screenDc = GetDC(nullptr);
        HDC memDc = CreateCompatibleDC(screenDc);

        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = bmpW;
        bi.bmiHeader.biHeight = -bmpH;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;

        void* bits = nullptr;
        HBITMAP hBmp = CreateDIBSection(memDc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (hBmp && bits) {
            BitmapData bd;
            Rect lockRect(0, 0, bmpW, bmpH);
            if (bmp.LockBits(&lockRect, ImageLockModeRead, PixelFormat32bppPARGB, &bd) == Ok) {
                for (int row = 0; row < bmpH; row++)
                    memcpy((BYTE*)bits + row * bmpW * 4, (BYTE*)bd.Scan0 + row * bd.Stride, bmpW * 4);
                bmp.UnlockBits(&bd);
            }

            HGDIOBJ old = SelectObject(memDc, hBmp);
            POINT pos = { x, y };
            SIZE size = { bmpW, bmpH };
            POINT src = { 0, 0 };
            BLENDFUNCTION blend = { AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA };
            UpdateLayeredWindow(hwnd, screenDc, &pos, &size, memDc, &src, 0, &blend, ULW_ALPHA);
            SelectObject(memDc, old);
            DeleteObject(hBmp);
        }
        DeleteDC(memDc);
        ReleaseDC(nullptr, screenDc);
    }

    static void onTick(HWND hwnd) {
        ULONGLONG t = GetTickCount64() - g_state.startTick;
        double td = (double)t;
        double life = g_state.closing ? std::min(td, LifeMs) : LifeMs;

        int bmpW = CardW + 2 * M, bmpH = CardH + 2 * M;
        RECT wa; SystemParametersInfo(SPI_GETWORKAREA, 0, &wa, 0);
        int targetX = wa.right - ScreenPad - CardW - M;
        int targetY = wa.bottom - ScreenPad - CardH - M;
        int offX = wa.right + 8;
        double travel = offX - targetX;

        double x; double alpha = 1.0;
        if (td < InMs) {
            x = targetX + travel * (1.0 - spring(td / InMs));
            alpha = clamp01(td / 180.0);
        }
        else if (td < life) {
            x = targetX;
        }
        else if (td < life + OutMs) {
            double p = (td - life) / OutMs;
            x = targetX + travel * inBack(p, 1.3);
            alpha = 1.0 - clamp01((p - 0.5) / 0.5);
        }
        else {
            KillTimer(hwnd, g_state.timerId);
            DestroyWindow(hwnd);
            g_state.hwnd = nullptr;
            return;
        }

        push(hwnd, bmpW, bmpH, td, g_state.title, g_state.message, life, (int)llround(x), targetY, (BYTE)(255 * alpha));
    }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
        case WM_TIMER:
            onTick(hwnd);
            return 0;
        case WM_LBUTTONDOWN:
            g_state.closing = true;
            return 0;
        case WM_NCHITTEST:
            return HTCLIENT;
        case WM_DESTROY:
            return 0;
        }
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    static void registerClassOnce(HINSTANCE hInst) {
        static bool done = false;
        if (done) return;
        WNDCLASS wc = {};
        wc.lpfnWndProc = WndProc;
        wc.hInstance = hInst;
        wc.lpszClassName = kClassName;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClass(&wc);
        done = true;
    }

    static void show(const wstring& message, const wstring& title = L"OBFUSCATOR // SYMBOLS") {
        HINSTANCE hInst = GetModuleHandle(nullptr);
        registerClassOnce(hInst);

        if (g_state.hwnd) {
            KillTimer(g_state.hwnd, g_state.timerId);
            DestroyWindow(g_state.hwnd);
            g_state.hwnd = nullptr;
        }

        g_state.title = title;
        g_state.message = message;
        g_state.closing = false;

        int bmpW = CardW + 2 * M, bmpH = CardH + 2 * M;
        HWND hwnd = CreateWindowEx(
            WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
            kClassName, L"", WS_POPUP,
            0, 0, bmpW, bmpH, nullptr, nullptr, hInst, nullptr);
        if (!hwnd) return;

        g_state.hwnd = hwnd;
        g_state.startTick = GetTickCount64();
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        g_state.timerId = SetTimer(hwnd, 1, 15, nullptr);
        onTick(hwnd);
    }
}

// ============================================================================
// GRABBER HELPERS
// ============================================================================
static wstring findDumpbin() {
    const wchar_t* roots[] = {
        L"C:\\Program Files\\Microsoft Visual Studio\\2022\\",
        L"C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\",
        L"C:\\Program Files\\Microsoft Visual Studio\\2019\\",
        L"C:\\Program Files (x86)\\Microsoft Visual Studio\\2019\\",
    };
    const wchar_t* editions[] = {
        L"Community", L"Professional", L"Enterprise", L"BuildTools", L"Preview", L"WDExpress"
    };
    for (auto root : roots) for (auto edition : editions) {
        wstring vsRoot = wstring(root) + edition + L"\\VC\\Tools\\MSVC\\";
        WIN32_FIND_DATAW fdVer;
        HANDLE hVer = FindFirstFileW((vsRoot + L"*").c_str(), &fdVer);
        if (hVer == INVALID_HANDLE_VALUE) continue;
        do {
            if (!(fdVer.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
            if (fdVer.cFileName[0] == L'.') continue;
            wstring candidate = vsRoot + fdVer.cFileName + L"\\bin\\Hostx64\\x64\\dumpbin.exe";
            if (GetFileAttributesW(candidate.c_str()) != INVALID_FILE_ATTRIBUTES) {
                FindClose(hVer);
                return candidate;
            }
        } while (FindNextFileW(hVer, &fdVer));
        FindClose(hVer);
    }
    return L"";
}

static wstring findLatestSdkIncludeDir() {
    wstring root = L"C:\\Program Files (x86)\\Windows Kits\\10\\Include\\";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((root + L"10.0.*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return L"";
    wstring best;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        wstring candidate = root + fd.cFileName + L"\\";
        if (candidate > best) best = candidate;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return best;
}

static wstring findLatestSdkLibRoot() {
    wstring inc = findLatestSdkIncludeDir();
    if (inc.empty()) return L"";
    size_t p = inc.rfind(L"\\Include\\");
    if (p == wstring::npos) return L"";
    wstring sdkRoot = inc.substr(0, p + 1);
    wstring ver = inc.substr(p + 9);
    while (!ver.empty() && ver.back() == L'\\') ver.pop_back();
    return sdkRoot + L"Lib\\" + ver + L"\\";
}

static wstring findMsvcIncludeDir() {
    wstring d = findDumpbin();
    if (d.empty()) return L"";
    size_t vp = d.find(L"\\VC\\Tools\\MSVC\\");
    if (vp == wstring::npos) return L"";
    wstring mr = d.substr(0, vp + 15);
    size_t vs = mr.size();
    size_t ve = d.find(L"\\bin\\", vs);
    if (ve == wstring::npos) return L"";
    return mr + d.substr(vs, ve - vs) + L"\\include\\";
}

typedef std::function<void(const wstring&)> PSOutputCallback;

static DWORD runPowerShell(const wstring& args, PSOutputCallback onLine) {
    wstring cmd = L"powershell.exe -NoProfile -ExecutionPolicy Bypass " + args;
    SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
    HANDLE hRead = nullptr, hWrite = nullptr;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) return (DWORD)-1;
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hWrite; si.hStdError = hWrite; si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi = {};
    std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back(L'\0');
    BOOL ok = CreateProcessW(nullptr, cmdBuf.data(), nullptr, nullptr,
        TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(hWrite);
    if (!ok) { CloseHandle(hRead); return (DWORD)-1; }
    char buf[4096]; DWORD read = 0; std::string acc;
    while (ReadFile(hRead, buf, sizeof(buf) - 1, &read, nullptr) && read > 0) {
        buf[read] = '\0'; acc += buf;
        size_t pos;
        while ((pos = acc.find('\r\n')) != std::string::npos) {
            std::string line = acc.substr(0, pos); acc.erase(0, pos + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (onLine) onLine(stringToWstring(line));
        }
    }
    if (!acc.empty() && onLine) onLine(stringToWstring(acc));
    CloseHandle(hRead);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD rc = (DWORD)-1; GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    return rc;
}

static wstring writeTempListFile(const vector<wstring>& lines) {
    wchar_t tmpDir[MAX_PATH], tmpPath[MAX_PATH];
    GetTempPathW(MAX_PATH, tmpDir);
    GetTempFileNameW(tmpDir, L"ofv", 0, tmpPath);
    std::ofstream f(tmpPath, std::ios::binary);
    for (auto& l : lines) f << wstringToString(l) << "\r\n";
    f.close();
    return tmpPath;
}

static void runDumpbinBatch(const wstring& dumpbin, const wstring& flag, const wstring& matchExpr,
    const vector<wstring>& files, PSOutputCallback onLine,
    std::function<void(size_t)> onProgress) {
    if (files.empty()) return;
    wstring listPath = writeTempListFile(files);
    wstringstream s;
    s << L"$files = Get-Content -LiteralPath '" << listPath << L"'; $i = 0; foreach ($p in $files) { $i++;"
        << L"$o = & '" << dumpbin << L"' " << flag << L" $p 2>$null; foreach ($l in $o) { if ($l -match '"
        << matchExpr << L"') { Write-Host $matches[1] } }"
        << L"Write-Host ('##' + $i + '##') }";
    wstring args = L"-NoProfile -ExecutionPolicy Bypass -Command \"" + s.str() + L"\"";
    runPowerShell(args, [&](const wstring& l) {
        if (l.size() > 4 && l.front() == L'#' && l.back() == L'#') {
            size_t n = wcstoul(l.substr(2, l.size() - 4).c_str(), nullptr, 10);
            if (onProgress) onProgress(n);
            return;
        }
        if (onLine) onLine(l);
        });
    DeleteFileW(listPath.c_str());
}

struct DevEnvCheck { bool hasDumpbin; wstring dumpbinPath; bool hasSdk; wstring sdkDir; };

static DevEnvCheck CheckDevEnvironment() {
    DevEnvCheck c;
    c.dumpbinPath = findDumpbin();
    c.hasDumpbin = !c.dumpbinPath.empty();
    c.sdkDir = findLatestSdkLibRoot();
    c.hasSdk = !c.sdkDir.empty();
    return c;
}

static bool writeSymbolSet(const wstring& path, const set<wstring>& syms) {
    std::ofstream f(wstringToString(path), std::ios::binary);
    if (!f) return false;
    f << "\xEF\xBB\xBF";
    for (const auto& s : syms) { if (s.empty()) continue; f << wstringToString(s) << "\r\n"; }
    return f.good();
}

struct GrabberHints {
    vector<wstring> dllNames;
    vector<wstring> libNames;
    vector<wstring> headerDirs;
};

static GrabberHints collectGrabberHints() {
    GrabberHints h;
    wchar_t sys[MAX_PATH] = {}; GetSystemDirectoryW(sys, MAX_PATH);
    wstring sysDir = wstring(sys) + L"\\";
    WIN32_FIND_DATAW fd;
    HANDLE hh = FindFirstFileW((sysDir + L"*.dll").c_str(), &fd);
    if (hh != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                h.dllNames.push_back(sysDir + fd.cFileName);
        } while (FindNextFileW(hh, &fd));
        FindClose(hh);
    }
    wstring libRoot = findLatestSdkLibRoot();
    if (!libRoot.empty()) {
        const wchar_t* arches[] = { L"x64", L"x86", L"arm64" };
        const wchar_t* kinds[] = { L"um", L"ucrt" };
        for (auto a : arches) for (auto k : kinds) {
            wstring sub = libRoot + k + L"\\" + a + L"\\";
            WIN32_FIND_DATAW fdl;
            HANDLE hl = FindFirstFileW((sub + L"*.lib").c_str(), &fdl);
            if (hl == INVALID_HANDLE_VALUE) continue;
            do {
                if (!(fdl.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                    h.libNames.push_back(sub + fdl.cFileName);
            } while (FindNextFileW(hl, &fdl));
            FindClose(hl);
        }
    }
    wstring incDir = findMsvcIncludeDir();
    if (!incDir.empty()) h.headerDirs.push_back(incDir);
    return h;
}

// ============================================================================
// APP STATE
// ============================================================================
enum class SymbolMode { Embedded, Generate };
static SymbolMode g_symbolMode = SymbolMode::Embedded;
static std::atomic<bool> g_grabberDone{ false };

static void ApplyMode() {
    if (g_symbolMode == SymbolMode::Embedded) {
        extractAllEmbeddedElements();
    }
    loadSymbolsFromElements();
}

static void LogSymbolCounts(const wchar_t* prefix) {
    LogMessage(wstring(prefix) + L": win32=" + to_wstring(g_generatedWin32Symbols.size()) +
        L" thirdparty=" + to_wstring(g_generatedThirdPartySymbols.size()) +
        L" headeronly=" + to_wstring(g_generatedHeaderOnlySymbols.size()) +
        L" net=" + to_wstring(g_generatedNetSymbols.size()), CLR_TEXT_DIM);
}

static DWORD WINAPI GrabberWorker(LPVOID) {
    wstring elements = getElementsDir();
    if (elements.empty()) { g_grabberDone.store(true); return 0; }
    LogMessage(L"=== GRABBER: writing to " + elements + L" ===", CLR_ACCENT);

    wstring dumpbin = findDumpbin();
    if (dumpbin.empty())
        LogMessage(L"  WARN: dumpbin not found — Win32/STL scan will produce nothing.", CLR_WARN);
    else
        LogMessage(L"  dumpbin: " + dumpbin, CLR_TEXT_DIM);

    GrabberHints hints = collectGrabberHints();
    LogMessage(L"  hints: " + to_wstring(hints.dllNames.size()) + L" dlls, " +
        to_wstring(hints.libNames.size()) + L" libs, " +
        to_wstring(hints.headerDirs.size()) + L" header dirs", CLR_TEXT_DIM);

    set<wstring> exports, libs, headers, net;

    if (!dumpbin.empty()) {
        LogMessage(L"  exports: scanning " + to_wstring(hints.dllNames.size()) + L" dlls (1 batched process)...", CLR_INFO);
        runDumpbinBatch(dumpbin, L"/exports",
            L"^\\s*\\d+\\s+[0-9A-Fa-f]+\\s+[0-9A-Fa-f]+\\s+([A-Za-z_]\\w*)\\s*(=.*)?$",
            hints.dllNames,
            [&](const wstring& l) { if (!l.empty()) exports.insert(l); },
            [&](size_t n) { if (n % 25 == 0 || n == hints.dllNames.size())
            LogMessage(L"  exports [" + to_wstring(n) + L"/" + to_wstring(hints.dllNames.size()) + L"]", CLR_TEXT_DIM); });
    }

    if (!dumpbin.empty()) {
        LogMessage(L"  libs: scanning " + to_wstring(hints.libNames.size()) + L" libs (1 batched process)...", CLR_INFO);
        runDumpbinBatch(dumpbin, L"/symbols",
            L"External\\s+\\|\\s+(\\S+)\\s*$",
            hints.libNames,
            [&](const wstring& l) {
                wstring sym = l;
                if (sym.rfind(L"__imp_", 0) == 0) sym = sym.substr(6);
                size_t at = sym.find(L'@');
                if (!sym.empty() && sym[0] == L'_' && at != wstring::npos) sym = sym.substr(1, at - 1);
                if (sym.empty() || sym[0] == L'?' || sym[0] == L'.') return;
                libs.insert(sym);
            },
            [&](size_t n) { if (n % 50 == 0 || n == hints.libNames.size())
            LogMessage(L"  libs    [" + to_wstring(n) + L"/" + to_wstring(hints.libNames.size()) + L"]", CLR_TEXT_DIM); });
    }

    for (const auto& dir : hints.headerDirs) {
        wstringstream s;
        s << L"Get-ChildItem -Path '" << dir << L"' -Recurse -Include *.h,*.hpp -File -ErrorAction SilentlyContinue | ForEach-Object { Select-String -Path $_.FullName -Pattern '^\\s*(?:inline\\s+|constexpr\\s+|static\\s+)*[A-Za-z_][\\w:<>,\\s\\*&]*\\b([A-Za-z_]\\w*)\\s*\\(' -ErrorAction SilentlyContinue | ForEach-Object { Write-Host $_.Matches[0].Groups[1].Value } }";
        wstring args = L"-NoProfile -ExecutionPolicy Bypass -Command \"" + s.str() + L"\"";
        runPowerShell(args, [&](const wstring& l) { if (!l.empty()) headers.insert(l); });
    }

    {
        wstringstream s;
        s << L"$roots = @('C:\\Program Files\\dotnet\\shared\\Microsoft.NETCore.App','C:\\Program Files\\dotnet\\shared\\Microsoft.AspNetCore.App','C:\\Program Files\\dotnet\\shared\\Microsoft.WindowsDesktop.App','C:\\Program Files (x86)\\Reference Assemblies\\Microsoft\\Framework\\.NETFramework');"
            L"foreach ($root in $roots) { if (-not (Test-Path $root)) { continue };"
            L"Get-ChildItem -Path $root -Recurse -Filter '*.dll' -ErrorAction SilentlyContinue | ForEach-Object {"
            L"  try { $asm = [System.Reflection.Assembly]::LoadFrom($_.FullName); foreach ($t in $asm.GetExportedTypes()) { if ($t.Name) { Write-Host $t.Name } } } catch {} } }";
        wstring args = L"-NoProfile -ExecutionPolicy Bypass -Command \"" + s.str() + L"\"";
        runPowerShell(args, [&](const wstring& l) { if (!l.empty()) net.insert(l); });
    }

    LogMessage(L"  collected: exports=" + to_wstring(exports.size()) +
        L" libs=" + to_wstring(libs.size()) +
        L" headers=" + to_wstring(headers.size()) +
        L" net=" + to_wstring(net.size()), CLR_TEXT_DIM);

    writeSymbolSet(elements + kElemWin32Exports, exports);
    writeSymbolSet(elements + kElemWin32Libs, libs);
    writeSymbolSet(elements + kElemStlHeaders, headers);
    writeSymbolSet(elements + kElemNetAssemblies, net);

    {
        wstring path = elements + kElemManifest;
        ofstream f(wstringToString(path), ios::binary);
        if (f) {
            SYSTEMTIME st; GetLocalTime(&st);
            f << "{\r\n  \"tool\": \"obfusvb\",\r\n  \"generatedAt\": \""
                << (int)st.wYear << "-" << (int)st.wMonth << "-" << (int)st.wDay << "T"
                << (int)st.wHour << ":" << (int)st.wMinute << ":" << (int)st.wSecond << "\",\r\n";
            f << "  \"counts\": {\r\n";
            f << "    \"win32_exports\": " << exports.size() << ",\r\n";
            f << "    \"win32_libs\": " << libs.size() << ",\r\n";
            f << "    \"stl_headers\": " << headers.size() << ",\r\n";
            f << "    \"net_assemblies\": " << net.size() << "\r\n";
            f << "  }\r\n}\r\n";
        }
    }

    LogMessage(L"=== GRABBER: done ===", CLR_SUCCESS);
    g_grabberDone.store(true);
    return 0;
}

// ============================================================================
// GUI
// ============================================================================
#define IDC_FILEPATH       100
#define IDC_BROWSE         101
#define IDC_CHK_CLASSES    102
#define IDC_CHK_CONTROLS   103
#define IDC_CHK_PUBLIC     104
#define IDC_CHK_CUSTOM     105
#define IDC_CUSTOM_NAMES   106
#define IDC_OBFUSCATE      107
#define IDC_LOG            108
#define IDC_PROGRESS       109
#define IDC_STATUS         110
#define IDC_LANG_COMBO     111
#define IDC_CHK_MACROS     112
#define IDC_CHK_LABELS     113
#define IDC_CHK_OPERATORS  114
#define IDC_CHK_NAMESPACES 115
#define IDC_CHK_TYPEDEFS   116
#define IDC_CHK_TEMPLATES  117
#define IDC_CHK_PRECOMP    118
#define IDC_BTN_EMBEDDED   120
#define IDC_BTN_GENERATE   121
#define IDC_BTN_REFRESH    122
#define IDC_CHK_O0O         130
#define IDC_CHK_VWV         131
#define IDC_CHK_I1L         132
#define IDC_CHK_DEADCODE    133
#define IDC_CHK_MIX         134
#define IDC_CMB_COUNT       135
#define IDC_CHK_STRENC      136
#define IDC_CHK_INJECT_DECRYPT 137
#define IDC_CHK_SKIP_ENCRYPTED 138
#define IDC_CHK_SKIP_EXTERNAL  139
#define IDC_CHK_STREXCL         140
#define IDC_EDIT_STREXCL        141
#define IDC_BTN_SHOWLOG         142
#define IDC_BTN_PROJECT         143

HWND hWndMain, hEditPath, hBtnBrowse, hBtnProject, hComboLang, hVersion, hTitleStatic;

// Project mode state. The existing engine remains responsible for each source file.
static bool g_processingProjectFile = false;
static bool g_lastSingleFileSucceeded = false;
static wstring g_projectRoot;
static wstring g_projectProjectDir;
static wstring g_projectFilePath;
static vector<wstring> g_solutionProjectFiles;
static vector<wstring> g_solutionProjectDirs;
static wstring g_projectOutputRoot;
static std::atomic<bool> g_obfuscationWorkerRunning(false);
static const UINT WM_OBFUSCATION_WORKER_DONE = WM_APP + 41;
static const UINT WM_APPEND_LOG_MESSAGE = WM_APP + 42;
static DWORD g_uiThreadId = 0;
struct AsyncLogPacket { wstring message; COLORREF color; };
static bool g_collectingProjectMaps = false;
static bool g_projectMapConflict = false;
static map<wstring, wstring, less<>> g_projectClassMap, g_projectMethodMap, g_projectFieldMap;
static map<wstring, set<wstring>, less<>> g_projectCallableParamNames;
static set<wstring> g_projectCrossProjectFields;
static map<wstring, wstring, less<>> g_projectVariableTypes;
static ClassMemberRenameMap g_projectClassMemberMap;
static CrossProjectMemberBindings g_projectMemberBindingsForCurrentFile;
// TEMPORARY TEST-ONLY TRACE: writes cross-project binding diagnostics to C:\log.txt.
static std::ofstream g_crossProjectTraceFile;
static void CrossProjectTrace(const wstring& message) {
    if (!g_crossProjectTraceFile.is_open()) return;
    g_crossProjectTraceFile << wstringToString(message) << "\r\n";
    g_crossProjectTraceFile.flush();
}
// Rename declarations are collected independently for each project. The
// solution-wide name generator remains shared so identical source spellings
// receive the same deterministic replacement wherever they occur.
struct ProjectRenameMaps {
    map<wstring, wstring, less<>> classes, methods, fields;
    map<wstring, set<wstring>, less<>> callableParams;
    set<wstring> crossProjectFields;
    // Receiver variable types collected across every source file in this project.
    map<wstring, wstring, less<>> variableTypes;
    // Declaring-class-owned member replacements, indexed by class then member.
    ClassMemberRenameMap classMembers;
    // Exact file/receiver/type/member relationships for qualified use sites.
    CrossProjectMemberBindings memberBindings;
};
// Solution-wide lexical symbol registry. Each record has a stable identity
// within this run and retains its declaring project plus every source file in
// which the identifier is referenced. The native token rewriter still performs
// edits; these are candidate use sites, not compiler-grade semantic bindings.
struct SolutionSymbolRecord {
    wstring id;
    wstring kind;
    wstring originalName;
    wstring replacementName;
    wstring declaringProject;
    vector<wstring> referenceProjects;
    vector<wstring> referenceFiles;
};
static vector<SolutionSymbolRecord> g_solutionSymbolRegistry;
// One distinct decryptor type/module name per transformed source file.
// Names progress mxcncbs, mxcncbss, mxcncbsss, ... across the solution.
static size_t g_projectDecryptorOrdinal = 0;
static wstring g_currentDecryptorName = L"mxcncbs";
static wstring NextProjectDecryptorName() {
    wstring name = L"mxcncbs";
    name.append(g_projectDecryptorOrdinal++, L's');
    return name;
}
static wstring ReplaceAllWide(wstring value, const wstring& from, const wstring& to) {
    if (from.empty()) return value;
    size_t pos = 0;
    while ((pos = value.find(from, pos)) != wstring::npos) {
        value.replace(pos, from.size(), to);
        pos += to.size();
    }
    return value;
}
HWND hChkO0o, hChkVWV, hChkI1L;
HWND hChkDeadCode, hChkMix, hCmbCount;
HWND hChkStrEnc, hChkInjectDecrypt, hChkSkipEncrypted;
HWND hChkSkipExternal;
HWND hLblAdvanced2;
HWND hChkStrExcl, hEditStrExcl;
HWND hChkClasses, hChkControls, hChkPublic, hChkCustom, hEditCustom;
HWND hBtnObfuscate, hLog, hProgress, hStatus;
HWND hBtnShowLog;
HWND hChkMacros, hChkLabels, hChkOperators, hChkNamespaces, hChkTypedefs, hChkTemplates, hChkPrecomp;
HWND hSegEmbedded, hSegGenerate, hBtnRefresh;
HFONT hFontUI, hFontMono, hFontBold, hFontTitle, hFontSmall, hFontMonoSmall, hFontSection, hFontTiny;

static int g_clientW = 1280;
static int g_clientH = 800;
static int g_stackHCache = 360;
static int g_cardLogHCache = 360;
static int g_actionCardTop = 0;
static int g_optCardTop = 0;
static int g_optCardH = 400;
static int g_logCardTop = 0;
static int g_logCardBottom = 0;

static bool g_logCollapsed = false;
static double g_logAnimT = 0.0;
static const int kShowLogBtnH = 34;

static int g_animTick = 0;

static bool g_glitchEnabled = true;
static ULONGLONG g_animStart = 0;
static ULONGLONG g_lastEff = 0;
static ULONGLONG g_tearNext = 40;
static ULONGLONG g_tearUntil = 0;
static int g_tearCount = 0;
static struct TearBand { int y; int h; int dx; } g_tears[3];
static ULONGLONG g_noiseNext = 0;
static int g_noiseCount = 0;
static struct NoiseSeg { int x; int len; int y; double k; } g_noiseSegs[60];
static ULONGLONG g_rollNext = 180;
static ULONGLONG g_rollUntil = 0;
static int g_ghostDx = 3;
static std::mt19937 g_glitchRng((unsigned int)std::time(nullptr) ^ (unsigned int)GetTickCount());

static RECT g_btnCloseRect = { 0,0,0,0 };
static RECT g_btnMinRect = { 0,0,0,0 };
static const int HEADER_H = 52;

static int CardX() { return 24; }
static int CardW() { return 620; }
static int ColAX() { return 24; }
static int ColAW() { return (g_clientW - 64) * 55 / 100; }
static int ColBX() { return ColAX() + ColAW() + 16; }
static int ColBW() { return g_clientW - ColBX() - 24; }
static int RightX() { return ColBX(); }
static int RightW() { return ColBW(); }
static int CardInner() { return 20; }

Lang GetSelectedLang() {
    int sel = (int)SendMessage(hComboLang, CB_GETCURSEL, 0, 0);
    switch (sel) { case 1: return Lang::CSharp; case 2: return Lang::Cpp; default: return Lang::VB; }
}

void InitFonts() {
    int dpi = GetDeviceCaps(GetDC(nullptr), LOGPIXELSY);
    int s = (dpi * 100) / 96;
    auto sz = [&](int pt) { return -MulDiv(pt, dpi, 72); };
    hFontUI = CreateFont(sz(9), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
    hFontSmall = CreateFont(sz(8), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
    hFontBold = CreateFont(sz(9), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
    hFontTitle = CreateFont(sz(15), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
    hFontSection = CreateFont(sz(8), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
    hFontMono = CreateFont(sz(9), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
    hFontMonoSmall = CreateFont(sz(8), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
    hFontTiny = CreateFont(sz(7), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
}

void LogMessage(const wchar_t* msg, COLORREF color) { LogMessage(wstring(msg ? msg : L""), color); }

// Worker threads enqueue log entries instead of synchronously editing the RichEdit
// control. This keeps long project runs from blocking on thousands of UI messages.
static void AppendLogMessageOnUiThread(const wstring& msg, COLORREF color) {
    if (!hLog) return;
    wchar_t ts[32]; SYSTEMTIME st; GetLocalTime(&st);
    swprintf_s(ts, L"%02d:%02d:%02d  ", st.wHour, st.wMinute, st.wSecond);

    int len = GetWindowTextLength(hLog);
    SendMessage(hLog, EM_SETSEL, len, len);
    CHARFORMAT2 cf = {}; cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_COLOR | CFM_FACE | CFM_SIZE;
    cf.crTextColor = CLR_TEXT_DIM; cf.yHeight = 160;
    wcscpy_s(cf.szFaceName, L"Consolas");
    SendMessage(hLog, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
    SendMessage(hLog, EM_REPLACESEL, 0, (LPARAM)ts);

    len = GetWindowTextLength(hLog);
    SendMessage(hLog, EM_SETSEL, len, len);
    cf.crTextColor = color;
    SendMessage(hLog, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
    SendMessage(hLog, EM_REPLACESEL, 0, (LPARAM)msg.c_str());
    len = GetWindowTextLength(hLog);
    SendMessage(hLog, EM_SETSEL, len, len);
    SendMessage(hLog, EM_REPLACESEL, 0, (LPARAM)L"\r\n");
    SendMessage(hLog, EM_SCROLLCARET, 0, 0);
}

void LogMessage(const wstring& msg, COLORREF color) {
    if (!hLog) return;
    if (g_uiThreadId != 0 && GetCurrentThreadId() != g_uiThreadId && hWndMain) {
        AsyncLogPacket* packet = new (std::nothrow) AsyncLogPacket{ msg, color };
        if (!packet) return;
        if (!PostMessageW(hWndMain, WM_APPEND_LOG_MESSAGE, 0, (LPARAM)packet)) delete packet;
        return;
    }
    AppendLogMessageOnUiThread(msg, color);
}

void UpdateCustomTextboxState() {
    BOOL c = (SendMessage(hChkCustom, BM_GETCHECK, 0, 0) == BST_CHECKED);
    EnableWindow(hEditCustom, c);
    if (!c) SetWindowText(hEditCustom, L"");
}

void UpdateStringEncryptionDependents() {
    BOOL strEncOn = (SendMessage(hChkStrEnc, BM_GETCHECK, 0, 0) == BST_CHECKED);
    EnableWindow(hChkInjectDecrypt, strEncOn);
    EnableWindow(hChkSkipEncrypted, strEncOn);
    EnableWindow(hChkStrExcl, strEncOn);
    BOOL exclOn = strEncOn && (SendMessage(hChkStrExcl, BM_GETCHECK, 0, 0) == BST_CHECKED);
    EnableWindow(hEditStrExcl, exclOn);
    if (!exclOn) SetWindowText(hEditStrExcl, L"");
}

void OnBrowse() {
    g_projectMode = false;
    g_projectRoot.clear();
    g_projectProjectDir.clear();
    g_projectFilePath.clear();
    g_solutionProjectFiles.clear();
    g_solutionProjectDirs.clear();
    wchar_t fn[MAX_PATH] = { 0 };
    Lang lang = GetSelectedLang();
    const wchar_t* filter =
        (lang == Lang::CSharp) ? L"C# (*.cs)\0*.cs\0All\0*.*\0" :
        (lang == Lang::Cpp) ? L"C/C++ (*.cpp;*.h)\0*.cpp;*.cc;*.cxx;*.h;*.hpp\0All\0*.*\0" :
        L"VB (*.vb)\0*.vb\0All\0*.*\0";
    OPENFILENAME ofn = {};
    ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hWndMain;
    ofn.lpstrFilter = filter; ofn.lpstrFile = fn; ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (GetOpenFileName(&ofn)) {
        SetWindowText(hEditPath, fn);
        EnableWindow(hBtnObfuscate, TRUE);
        LogMessage(wstring(L"Selected: ") + fn, CLR_INFO);
    }
}

static bool IsProjectSourceFile(const wstring& path, Lang lang) {
    wstring ext = toLowerW(path.substr(path.find_last_of(L'.') == wstring::npos ? path.size() : path.find_last_of(L'.')));
    if (lang == Lang::CSharp) return ext == L".cs";
    if (lang == Lang::VB) return ext == L".vb";
    return ext == L".c" || ext == L".cc" || ext == L".cpp" || ext == L".cxx" ||
        ext == L".h" || ext == L".hh" || ext == L".hpp" || ext == L".hxx";
}

static bool IsSkippedProjectDirectory(const wstring& name) {
    wstring n = toLowerW(name);
    return n == L"." || n == L".." || n == L"bin" || n == L"obj" || n == L".vs" ||
        n == L".git" || n == L".svn" || n == L".idea" ||
        n == L"_obfuscatedproject";
}

static void CollectProjectSources(const wstring& folder, Lang lang, vector<wstring>& files) {
    wstring pattern = folder;
    if (!pattern.empty() && pattern.back() != L'\\') pattern += L"\\";
    pattern += L"*";
    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        wstring name = fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && !IsSkippedProjectDirectory(name) && !iequals(name, L"packages")) {
                wstring child = folder;
                if (!child.empty() && child.back() != L'\\') child += L"\\";
                CollectProjectSources(child + name, lang, files);
            }
        }
        else {
            wstring full = folder;
            if (!full.empty() && full.back() != L'\\') full += L"\\";
            full += name;
            wstring lower = toLowerW(name);
            if (IsProjectSourceFile(full, lang) &&
                lower.find(L"_obfuscated.") == wstring::npos)
                files.push_back(full);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static bool CopyProjectTree(const wstring& source, const wstring& destination) {
    // Copy the complete project tree, not just the folders needed by the
    // selected-language source scan.  This preserves solution/project files,
    // resources, assets, configuration, and the original relative layout.
    if (!CreateDirectoryW(destination.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    wstring pattern = source;
    if (!pattern.empty() && pattern.back() != L'\\') pattern += L"\\";
    pattern += L"*";
    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do {
        wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        wstring src = source, dst = destination;
        if (!src.empty() && src.back() != L'\\') src += L"\\";
        if (!dst.empty() && dst.back() != L'\\') dst += L"\\";
        src += name; dst += name;
        // Do not follow junctions/symlinks: they can point outside the project
        // or back into an ancestor and cause recursive copying loops.
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!CopyProjectTree(src, dst)) ok = false;
        }
        else {
            if (!CopyFileW(src.c_str(), dst.c_str(), FALSE)) {
                DWORD err = GetLastError();
                LogMessage(L"ERROR: copy failed: " + src + L" (Win32 error " + to_wstring(err) + L")", CLR_ERROR);
                ok = false;
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

static wstring ProjectOutputPathFor(const wstring& inputPath) {
    if (!g_projectMode || !g_processingProjectFile || g_projectOutputRoot.empty()) return L"";

    // Project mode transforms the already-copied _OBF tree in place.
    wstring outputRoot = g_projectOutputRoot;
    if (!outputRoot.empty() && outputRoot.back() != L'\\') outputRoot += L"\\";
    if (inputPath.size() >= outputRoot.size() &&
        _wcsnicmp(inputPath.c_str(), outputRoot.c_str(), outputRoot.size()) == 0)
        return inputPath;

    // Never route a project-mode write back to the original project.
    return L"";
}

static wstring ParentDirectory(const wstring& path) {
    size_t p = path.find_last_of(L"\\/");
    return p == wstring::npos ? L"." : (p == 0 ? path.substr(0, 1) : path.substr(0, p));
}
static wstring JoinPath(const wstring& a, const wstring& b) {
    if (a.empty()) return b;
    return a + ((a.back() == L'\\' || a.back() == L'/') ? L"" : L"\\") + b;
}
static bool FindProjectsInSolution(const wstring& slnPath, Lang lang, vector<wstring>& projectPaths) {
    projectPaths.clear();
    ifstream in(slnPath.c_str(), ios::binary);
    if (!in) return false;

    const string wanted = (lang == Lang::CSharp) ? ".csproj" :
        (lang == Lang::VB) ? ".vbproj" : ".vcxproj";
    const wstring solutionDir = ParentDirectory(slnPath);
    set<wstring, less<>> seen;
    string line;

    while (getline(in, line)) {
        // Visual Studio solution project records contain these quoted fields:
        // project type GUID, display name, relative project path, and project GUID.
        size_t q1 = line.find('"');
        if (q1 == string::npos) continue;
        size_t q2 = line.find('"', q1 + 1);
        if (q2 == string::npos) continue;
        size_t q3 = line.find('"', q2 + 1); // project display name
        if (q3 == string::npos) continue;
        size_t q4 = line.find('"', q3 + 1);
        if (q4 == string::npos) continue;
        size_t q5 = line.find('"', q4 + 1); // relative .csproj/.vbproj/.vcxproj path
        if (q5 == string::npos) continue;
        size_t q6 = line.find('"', q5 + 1);
        if (q6 == string::npos) continue;

        string rel = line.substr(q5 + 1, q6 - q5 - 1);
        string low = rel;
        transform(low.begin(), low.end(), low.begin(),
            [](unsigned char c) { return (char)tolower(c); });
        if (low.size() < wanted.size() ||
            low.compare(low.size() - wanted.size(), wanted.size(), wanted) != 0)
            continue;

        wstring relativePath = stringToWstring(rel);
        replace(relativePath.begin(), relativePath.end(), L'/', L'\\');
        wstring fullPath = JoinPath(solutionDir, relativePath);
        if (GetFileAttributesW(fullPath.c_str()) == INVALID_FILE_ATTRIBUTES) continue;

        wstring key = toLowerW(fullPath);
        if (seen.insert(key).second) projectPaths.push_back(fullPath);
    }

    return !projectPaths.empty();
}
void OnBrowseProject() {
    wchar_t selected[MAX_PATH * 4] = {};
    const wchar_t* filter = L"Visual Studio solutions and projects (*.sln;*.csproj;*.vbproj;*.vcxproj)\0*.sln;*.csproj;*.vbproj;*.vcxproj\0Solution (*.sln)\0*.sln\0C# project (*.csproj)\0*.csproj\0VB project (*.vbproj)\0*.vbproj\0C++ project (*.vcxproj)\0*.vcxproj\0All files (*.*)\0*.*\0\0";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hWndMain;
    ofn.lpstrFilter = filter; ofn.lpstrFile = selected; ofn.nMaxFile = (DWORD)_countof(selected);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrTitle = L"Open a Visual Studio solution or project";
    if (!GetOpenFileNameW(&ofn)) return;

    wstring chosen = selected;
    wstring ext = toLowerW(chosen.substr(chosen.find_last_of(L'.') == wstring::npos ? chosen.size() : chosen.find_last_of(L'.')));
    wstring projectFile = chosen;
    wstring solutionRoot;
    vector<wstring> selectedProjects;
    if (ext == L".sln") {
        solutionRoot = ParentDirectory(chosen);
        Lang preferredLang = GetSelectedLang();
        bool found = FindProjectsInSolution(chosen, preferredLang, selectedProjects);
        if (!found && preferredLang != Lang::CSharp)
            found = FindProjectsInSolution(chosen, Lang::CSharp, selectedProjects);
        if (!found && preferredLang != Lang::VB)
            found = FindProjectsInSolution(chosen, Lang::VB, selectedProjects);
        if (!found && preferredLang != Lang::Cpp)
            found = FindProjectsInSolution(chosen, Lang::Cpp, selectedProjects);
        if (!found) {
            LogMessage(L"ERROR: no supported .csproj, .vbproj, or .vcxproj was found in this solution.", CLR_ERROR);
            return;
        }
        projectFile = selectedProjects.front();
    }
    else if (ext == L".csproj" || ext == L".vbproj" || ext == L".vcxproj") {
        solutionRoot = ParentDirectory(chosen);
        projectFile = chosen;
        selectedProjects.push_back(chosen);
    }
    else {
        LogMessage(L"ERROR: choose a .sln, .csproj, .vbproj, or .vcxproj file.", CLR_ERROR);
        return;
    }

    wstring projectExt = toLowerW(projectFile.substr(
        projectFile.find_last_of(L'.') == wstring::npos ? projectFile.size() : projectFile.find_last_of(L'.')));
    int langIndex = projectExt == L".vbproj" ? 0 : projectExt == L".csproj" ? 1 : 2;
    SendMessage(hComboLang, CB_SETCURSEL, langIndex, 0);
    SendMessage(hWndMain, WM_COMMAND, MAKEWPARAM(IDC_LANG_COMBO, CBN_SELCHANGE), (LPARAM)hComboLang);

    g_projectMode = true;
    g_projectRoot = solutionRoot;
    g_projectProjectDir = ParentDirectory(projectFile);
    g_projectFilePath = projectFile;
    g_solutionProjectFiles = selectedProjects;
    g_solutionProjectDirs.clear();
    set<wstring, less<>> seenProjectDirs;
    for (const auto& selectedProject : selectedProjects) {
        wstring projectDir = ParentDirectory(selectedProject);
        wstring key = toLowerW(projectDir);
        if (seenProjectDirs.insert(key).second)
            g_solutionProjectDirs.push_back(projectDir);
    }

    SetWindowText(hEditPath, chosen.c_str());
    EnableWindow(hBtnObfuscate, TRUE);
    LogMessage(L"Solution/project selected: " + chosen, CLR_INFO);
    if (ext == L".sln") {
        LogMessage(L"Projects discovered for selected language: " +
            to_wstring(g_solutionProjectFiles.size()), CLR_SUCCESS);
        for (const auto& selectedProject : g_solutionProjectFiles)
            LogMessage(L"  + " + selectedProject, CLR_TEXT_DIM);
    }
    else {
        LogMessage(L"Resolved project: " + projectFile, CLR_SUCCESS);
    }
    LogMessage(L"The complete solution/project tree will be copied once to a sibling _OBF folder; all discovered project sources will be scanned and rewritten inside that copy.", CLR_TEXT_DIM);
}

static bool EnsureParentDirectoryExists(const wstring& filePath) {
    wstring parent = ParentDirectory(filePath);
    if (parent.empty()) return true;
    int rc = SHCreateDirectoryExW(nullptr, parent.c_str(), nullptr);
    return rc == ERROR_SUCCESS || rc == ERROR_ALREADY_EXISTS || rc == ERROR_FILE_EXISTS;
}

static wstring BuildObfuscatedOutputPath(const wstring& inputPath, Lang lang) {
    wstring projectPath = ProjectOutputPathFor(inputPath);
    if (!projectPath.empty()) return projectPath;
    size_t ls = inputPath.find_last_of(L"\\/"), ld = inputPath.find_last_of(L'.');
    wstring dir = (ls == wstring::npos) ? L"" : inputPath.substr(0, ls + 1);
    wstring name = (ls == wstring::npos) ? inputPath : inputPath.substr(ls + 1);
    wstring base = (ld == wstring::npos || ld < ls) ? name : name.substr(0, ld - (ls + 1));
    wstring defExt = (lang == Lang::CSharp) ? L".cs" : (lang == Lang::Cpp) ? L".cpp" : L".vb";
    wstring ext = (ld == wstring::npos || ld < ls) ? defExt : name.substr(ld - (ls + 1));
    return dir + base + L"_Obfuscated" + ext;
}

static void MergeProjectSymbolMap(map<wstring, wstring, less<>>& target,
    const map<wstring, wstring, less<>>& source) {
    for (const auto& kv : source) {
        auto it = target.find(kv.first);
        if (it != target.end() && it->second != kv.second) g_projectMapConflict = true;
        else target.emplace(kv.first, kv.second);
    }
}

void OnObfuscateProject();

vector<wstring> ParseCustomNames(HWND hEdit = hEditCustom) {
    vector<wstring> r;
    int len = GetWindowTextLength(hEdit);
    if (len == 0) return r;
    vector<wchar_t> buf(len + 1);
    GetWindowText(hEdit, buf.data(), len + 1);
    wstring text(buf.data()); size_t st = 0;
    while (st < text.length()) {
        size_t c = text.find(L',', st);
        wstring p;
        if (c == wstring::npos) { p = text.substr(st); st = text.length(); }
        else { p = text.substr(st, c - st); st = c + 1; }
        p.erase(0, p.find_first_not_of(L" \t\r\n"));
        p.erase(p.find_last_not_of(L" \t\r\n") + 1);
        if (!p.empty()) r.push_back(p);
    }
    return r;
}

void OnRefreshSymbols() {
    LogMessage(L"=== reloading symbols from .\\elements\\ ===", CLR_ACCENT);
    loadSymbolsFromElements();
    LogSymbolCounts(L"  loaded");
}

void OnGenerateFromSystem() {
    DevEnvCheck env = CheckDevEnvironment();
    if (!env.hasDumpbin) {
        LogMessage(L"=== GENERATE (dev): aborted — dumpbin.exe not found ===", CLR_ERROR);
        SymbolToast::show(L"Can't generate: dumpbin.exe not found.\r\nInstall Visual Studio / Build Tools with the "
            L"\"Desktop development with C++\" workload, then try again.", L"DEV TOOLS REQUIRED");
        return;
    }
    LogMessage(L"=== GENERATE (dev) — writing to .\\elements\\ ===", CLR_ACCENT);
    LogMessage(L"  dumpbin: " + env.dumpbinPath, CLR_TEXT_DIM);
    if (env.hasSdk) LogMessage(L"  Windows SDK libs: " + env.sdkDir, CLR_TEXT_DIM);
    else {
        LogMessage(L"  WARN: Windows SDK lib folder not found — Win32 .lib symbol scan will be skipped.", CLR_WARN);
        SymbolToast::show(L"Windows SDK libs not found.\r\nWin32 export/DLL scan will still run, but .lib symbol "
            L"scanning will be skipped.", L"PARTIAL DEV ENVIRONMENT");
    }
    ShowWindow(hProgress, SW_SHOW);
    SendMessage(hProgress, PBM_SETPOS, 0, 0);
    SetWindowText(hStatus, L"generating from system...");
    g_grabberDone.store(false);
    HANDLE th = CreateThread(nullptr, 0, GrabberWorker, nullptr, 0, nullptr);
    int anim = 0;
    while (!g_grabberDone.load()) {
        MSG m;
        while (PeekMessage(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessage(&m); }
        SendMessage(hProgress, PBM_SETPOS, anim++ % 100, 0);
        DWORD wr = MsgWaitForMultipleObjects(1, &th, FALSE, 100, QS_ALLINPUT);
        if (wr == WAIT_OBJECT_0) break;
    }
    CloseHandle(th);
    SendMessage(hProgress, PBM_SETPOS, 100, 0);
    ShowWindow(hProgress, SW_HIDE);
    loadSymbolsFromElements();
    LogSymbolCounts(L"  reloaded");
    SetWindowText(hStatus, L"generation complete");
}

static vector<pair<wstring, bool>> CollectCheckboxStates() {
    auto chk = [](HWND h) -> bool { return h && SendMessage(h, BM_GETCHECK, 0, 0) == BST_CHECKED; };
    vector<pair<wstring, bool>> v = {
        { L"Exclude class names",          chk(hChkClasses) },
        { L"Exclude control names",        chk(hChkControls) },
        { L"Skip public declarations",     chk(hChkPublic) },
        { L"Exclude custom names",         chk(hChkCustom) },
        { L"Preserve macros",              chk(hChkMacros) },
        { L"Preserve labels",         chk(hChkLabels) },
        { L"Preserve operators",           chk(hChkOperators) },
        { L"Preserve namespaces",          chk(hChkNamespaces) },
        { L"Preserve typedefs",            chk(hChkTypedefs) },
        { L"Preserve templates",           chk(hChkTemplates) },
        { L"Skip preprocessor #if 0 blocks",           chk(hChkPrecomp) },
        { L"Name style: O0o",              chk(hChkO0o) },
        { L"Name style: vWw",              chk(hChkVWV) },
        { L"Name style: I1lL",             chk(hChkI1L) },
        { L"Dead code injection",             chk(hChkDeadCode) },
        { L"Interleave code",              chk(hChkMix) },
        { L"String encryption",              chk(hChkStrEnc) },
        { L"Inject decrypt module",             chk(hChkInjectDecrypt) },
        { L"Skip already-encrypted strings",           chk(hChkSkipEncrypted) },
        { L"Custom string exclusion list",     chk(hChkStrExcl) },
        { L"Skip external members",        chk(hChkSkipExternal) },
    };
    return v;
}

static void LayoutControls(HWND hwnd);

// ============================================================================
// XAML PAIRING (C# only)
// ============================================================================
static const wregex& XamlEventAttrRegex() {
    static const wregex re(LR"XN((?:Click|MouseDown|MouseUp|MouseMove|MouseEnter|MouseLeave|MouseWheel|MouseLeftButtonDown|MouseLeftButtonUp|MouseRightButtonDown|MouseRightButtonUp|PreviewMouseDown|PreviewMouseUp|PreviewMouseMove|PreviewMouseLeftButtonDown|PreviewMouseLeftButtonUp|PreviewMouseRightButtonDown|PreviewMouseRightButtonUp|KeyDown|KeyUp|PreviewKeyDown|PreviewKeyUp|TextInput|PreviewTextInput|GotFocus|LostFocus|GotKeyboardFocus|LostKeyboardFocus|Loaded|Unloaded|Closing|Closed|SizeChanged|TextChanged|SelectionChanged|Checked|Unchecked|DragEnter|DragOver|DragLeave|Drop|ContentRendered|StateChanged|Activated|Deactivated|DataContextChanged|ValueChanged|Initialized|Tapped|DoubleTapped|PointerPressed|PointerMoved|PointerReleased)\s*=\s*"([A-Za-z_]\w*)")XN");
    return re;
}

static vector<wstring> ExtractXamlDeclaredNames(const wstring& xaml) {
    vector<wstring> names;
    try {
        wregex nameRe(LR"XN((?:^|[\s<])(?:x:Name|Name)\s*=\s*"([A-Za-z_]\w*)")XN");
        for (wsregex_iterator it(xaml.begin(), xaml.end(), nameRe), end; it != end; ++it)
            names.push_back((*it)[1].str());
        for (wsregex_iterator it(xaml.begin(), xaml.end(), XamlEventAttrRegex()), end; it != end; ++it)
            names.push_back((*it)[1].str());
    }
    catch (const regex_error&) {
        LogMessage(L"WARN: XAML pairing: name scan failed (regex_error).", CLR_WARN);
    }
    return names;
}

static bool XamlLookupObfName(const wstring& name,
    const map<wstring, wstring, less<>>& classMap,
    const map<wstring, wstring, less<>>& methodMap,
    const map<wstring, wstring, less<>>& fieldMap,
    wstring& outObf) {
    auto itC = classMap.find(name); if (itC != classMap.end()) { outObf = itC->second; return true; }
    auto itM = methodMap.find(name); if (itM != methodMap.end()) { outObf = itM->second; return true; }
    auto itF = fieldMap.find(name); if (itF != fieldMap.end()) { outObf = itF->second; return true; }
    return false;
}

static vector<wstring> FindUnresolvedXamlHandlers(const wstring& xamlOriginal, ObfuscationEngine& engine) {
    vector<wstring> missing;
    set<wstring> seen;
    try {
        for (wsregex_iterator it(xamlOriginal.begin(), xamlOriginal.end(), XamlEventAttrRegex()), end; it != end; ++it) {
            wstring name = (*it)[1].str();
            if (!seen.insert(name).second) continue;
            if (engine.getMethodMap().count(name) || engine.getFieldMap().count(name) || engine.getPreserveSet().count(name)) continue;
            missing.push_back(name);
        }
    }
    catch (const regex_error&) {
        LogMessage(L"WARN: XAML pairing: verification scan failed (regex_error).", CLR_WARN);
    }
    return missing;
}

static wstring BuildXamlVerificationReport(const wstring& xamlOriginal, ObfuscationEngine& engine) {
    wstringstream out;
    set<wstring> seen;
    try {
        for (wsregex_iterator it(xamlOriginal.begin(), xamlOriginal.end(), XamlEventAttrRegex()), end; it != end; ++it) {
            wstring name = (*it)[1].str();
            if (!seen.insert(name).second) continue;
            out << L"  " << name << L": ";
            auto itM = engine.getMethodMap().find(name);
            auto itF = engine.getFieldMap().find(name);
            if (itM != engine.getMethodMap().end()) out << L"renamed (method) -> " << itM->second;
            else if (itF != engine.getFieldMap().end()) out << L"renamed (field) -> " << itF->second;
            else if (engine.getPreserveSet().count(name)) out << L"preserved";
            else out << L"UNRESOLVED";
            out << L"\r\n";
        }
    }
    catch (const regex_error&) {
        LogMessage(L"WARN: XAML pairing: verification report scan failed (regex_error).", CLR_WARN);
    }
    return out.str();
}

static int ReplaceCapturedNamesIfMapped(wstring& text, const wregex& re,
    const function<bool(const wstring&, wstring&)>& lookup) {
    wstring out;
    out.reserve(text.size());
    size_t last = 0;
    int count = 0;
    for (wsregex_iterator it(text.begin(), text.end(), re), end; it != end; ++it) {
        auto& m = *it;
        size_t g1start = (size_t)m.position(1);
        size_t g1end = g1start + (size_t)m.length(1);
        wstring name = m[1].str();
        wstring obfName;
        out.append(text, last, g1start - last);
        if (lookup(name, obfName)) { out += obfName; count++; }
        else out += name;
        last = g1end;
    }
    out.append(text, last, text.size() - last);
    text.swap(out);
    return count;
}

struct XamlPairInfo {
    bool active = false;
    bool rewrite = false;
    wstring xamlPath;
    wstring xamlOriginalText;
};

static XamlPairInfo PrepareXamlPairing(const wstring& csPath, Lang lang, ObfuscationEngine& engine) {
    XamlPairInfo info;
    if (lang != Lang::CSharp) return info;

    static const wstring suffix = L".xaml.cs";
    if (csPath.size() <= suffix.size()) return info;
    if (toLowerW(csPath.substr(csPath.size() - suffix.size())) != suffix) return info;

    wstring xamlPath = csPath.substr(0, csPath.size() - 3);
    if (GetFileAttributes(xamlPath.c_str()) == INVALID_FILE_ATTRIBUTES) return info;

    wstring fileOnly = xamlPath;
    size_t slashPos = fileOnly.find_last_of(L"\\/");
    if (slashPos != wstring::npos) fileOnly = fileOnly.substr(slashPos + 1);

    wstring prompt =
        L"A matching XAML file was found:\r\n\r\n    " + fileOnly +
        L"\r\n\r\nCreate a rewritten copy whose x:Name / Name / {Binding} / {x:Bind} / "
        L"{TemplateBinding} references and event-handler attributes (Click=, "
        L"MouseDown=, KeyDown=, etc.) match the obfuscated .cs names?\r\n\r\n"
        L"This writes a NEW file (the same \"_Obfuscated\" naming the .cs output "
        L"uses) -- your original " + fileOnly + L" is never modified.\r\n\r\n"
        L"Choose No to instead keep every name declared in the XAML un-obfuscated "
        L"on the C# side, so the existing XAML keeps working unmodified.";
    int choice = MessageBox(hWndMain, prompt.c_str(), L"XAML pairing detected", MB_YESNO | MB_ICONQUESTION);

    ifstream ifs(xamlPath.c_str(), ios::binary);
    if (!ifs) {
        LogMessage(L"WARNING: XAML pairing: could not open \"" + fileOnly + L"\" -- skipped.", CLR_WARN);
        return info;
    }
    string utf8xaml((istreambuf_iterator<char>(ifs)), istreambuf_iterator<char>());
    ifs.close();
    if (utf8xaml.size() >= 3 &&
        (unsigned char)utf8xaml[0] == 0xEF &&
        (unsigned char)utf8xaml[1] == 0xBB &&
        (unsigned char)utf8xaml[2] == 0xBF)
        utf8xaml.erase(0, 3);
    wstring xamlText = stringToWstring(utf8xaml);

    info.active = true;
    info.xamlPath = xamlPath;
    info.xamlOriginalText = xamlText;

    // FIX 4: refuse to pair against a previous _Obfuscated output. Pairing
    // against the wrong side of a prior run is what produced the friendly
    // "OnMouseLeftButtonDown"-style names in the broken pair.
    if (endsWithW(toLowerW(xamlPath), L"_obfuscated.xaml")) {
        LogMessage(L"WARNING: XAML pairing: sibling \"" + fileOnly + L"\" is itself a previous _Obfuscated output — skipping pairing.", CLR_WARN);
        info.active = false;
        return info;
    }

    if (choice == IDYES) {
        info.rewrite = true;
        LogMessage(L"XAML pairing: \"" + fileOnly + L"\" will be rewritten after obfuscation.", CLR_INFO);
    }
    else {
        vector<wstring> declared = ExtractXamlDeclaredNames(xamlText);
        if (!declared.empty()) {
            engine.addPreserveList(declared);
            LogMessage(L"XAML pairing: preserving " + to_wstring(declared.size()) +
                L" name(s) declared in \"" + fileOnly + L"\" so the XAML keeps matching.", CLR_TEXT_DIM);
        }
    }
    return info;
}

static wstring XamlObfuscatedOutputPath(const wstring& xamlPath) {
    size_t ls = xamlPath.find_last_of(L"\\/");
    size_t ld = xamlPath.find_last_of(L'.');
    wstring dir = (ls == wstring::npos) ? L"" : xamlPath.substr(0, ls + 1);
    wstring name = (ls == wstring::npos) ? xamlPath : xamlPath.substr(ls + 1);
    wstring base = (ld == wstring::npos || ld < ls) ? name : name.substr(0, ld - (ls + 1));
    wstring ext = (ld == wstring::npos || ld < ls) ? L".xaml" : name.substr(ld - (ls + 1));
    return dir + base + L"_Obfuscated" + ext;
}

// FIX 3: RewriteXamlToMatch now hard-fails on ANY handler attribute that is
// neither a value in one of the maps (i.e. actually renamed) nor present in
// preserveSet (deliberately kept). This is the check that catches the
// OnMouseLeftButtonDown / OnBorderMouseDown dangling-reference class of bug
// before the .xaml or .cs is written.
static bool RewriteXamlToMatch(const XamlPairInfo& xamlPair, ObfuscationEngine& engine) {
    wstring rewritten = xamlPair.xamlOriginalText;

    function<bool(const wstring&, wstring&)> lookup = [&](const wstring& name, wstring& obf) -> bool {
        return XamlLookupObfName(name, engine.getClassMap(), engine.getMethodMap(), engine.getFieldMap(), obf);
        };

    int replaced = 0;
    try {
        wregex nameAttrRe(LR"XN((?:^|[\s<])(?:x:Name|Name)\s*=\s*"([A-Za-z_]\w*)")XN");
        wregex bindingRe(LR"(\{Binding\s+([A-Za-z_]\w*)\s*\})");
        wregex xBindRe(LR"(\{x:Bind\s+([A-Za-z_]\w*)\s*\})");
        wregex templateBindingRe(LR"(\{TemplateBinding\s+([A-Za-z_]\w*)\s*\})");
        replaced += ReplaceCapturedNamesIfMapped(rewritten, nameAttrRe, lookup);
        replaced += ReplaceCapturedNamesIfMapped(rewritten, bindingRe, lookup);
        replaced += ReplaceCapturedNamesIfMapped(rewritten, xBindRe, lookup);
        replaced += ReplaceCapturedNamesIfMapped(rewritten, templateBindingRe, lookup);
        replaced += ReplaceCapturedNamesIfMapped(rewritten, XamlEventAttrRegex(), lookup);
    }
    catch (const regex_error&) {
        LogMessage(L"WARNING: XAML pairing: rewrite failed (regex_error) -- nothing written.", CLR_WARN);
        return false;
    }

    // FIX 3: strict verification -- every handler attribute in the rewritten
    // XAML must be either an actual obfuscated value or a preserved name.
    vector<wstring> unmappedHandlers;
    try {
        set<wstring> seen;
        for (wsregex_iterator it(rewritten.begin(), rewritten.end(), XamlEventAttrRegex()), end; it != end; ++it) {
            wstring name = (*it)[1].str();
            if (!seen.insert(name).second) continue;

            bool isRenamedValue = false;
            for (auto* m : { &engine.getClassMap(), &engine.getMethodMap(), &engine.getFieldMap() }) {
                for (auto& kv : *m) if (kv.second == name) { isRenamedValue = true; break; }
                if (isRenamedValue) break;
            }
            if (isRenamedValue) continue;
            if (engine.getPreserveSet().count(name)) continue;
            unmappedHandlers.push_back(name);
        }
    }
    catch (const regex_error&) {
        LogMessage(L"WARNING: XAML pairing: verification scan failed (regex_error) -- nothing written.", CLR_WARN);
        return false;
    }
    if (!unmappedHandlers.empty()) {
        wstring list;
        for (size_t i = 0; i < unmappedHandlers.size(); i++) { if (i) list += L", "; list += unmappedHandlers[i]; }
        LogMessage(L"WARNING: XAML pairing: handler attribute(s) neither renamed nor preserved: " +
            list + L". Nothing written.", CLR_WARN);
        return false;
    }

    wstring outPath = XamlObfuscatedOutputPath(xamlPair.xamlPath);
    ofstream xout(outPath.c_str(), ios::binary);
    if (!xout) {
        LogMessage(L"WARNING: XAML pairing: could not create \"" + outPath + L"\".", CLR_WARN);
        return false;
    }
    xout << wstringToString(rewritten);
    xout.close();

    LogMessage(L"XAML pairing: wrote " + to_wstring(replaced) + L" rewritten reference(s) to \"" +
        outPath + L"\" (source XAML left unmodified).", CLR_SUCCESS);
    return true;
}

// ============================================================================
// ON-OBFUSCATE
// ============================================================================
void OnObfuscate() {
    if (!g_obfuscationWorkerRunning.load()) {
        bool expected = false;
        if (!g_obfuscationWorkerRunning.compare_exchange_strong(expected, true)) return;
        EnableWindow(hBtnObfuscate, FALSE); EnableWindow(hBtnBrowse, FALSE); if (hBtnProject) EnableWindow(hBtnProject, FALSE);
        SetWindowText(hStatus, L"working in background...");
        try {
            std::thread([=]() {
                try {
                    if (g_projectMode) OnObfuscateProject();
                    else OnObfuscate();
                }
                catch (const std::exception& ex) {
                    LogMessage(L"FATAL WORKER ERROR: " + stringToWstring(ex.what()), CLR_ERROR);
                }
                catch (...) {
                    LogMessage(L"FATAL WORKER ERROR: unknown background failure.", CLR_ERROR);
                }
                PostMessageW(hWndMain, WM_OBFUSCATION_WORKER_DONE, 0, 0);
                }).detach();
        }
        catch (...) {
            g_obfuscationWorkerRunning = false;
            EnableWindow(hBtnObfuscate, TRUE); EnableWindow(hBtnBrowse, TRUE); if (hBtnProject) EnableWindow(hBtnProject, TRUE);
            LogMessage(L"ERROR: could not start background worker.", CLR_ERROR);
        }
        return;
    }
    if (g_projectMode && !g_processingProjectFile) { OnObfuscateProject(); return; }
    g_lastSingleFileSucceeded = false;

    wchar_t path[MAX_PATH * 4] = {};
    GetWindowText(hEditPath, path, (int)(sizeof(path) / sizeof(path[0])));
    if (GetFileAttributes(path) == INVALID_FILE_ATTRIBUTES) {
        LogMessage(L"ERROR: File does not exist.", CLR_ERROR);
        return;
    }

    if (!symbolsFolderHasFiles()) {
        LogMessage(L"ERROR: .\\elements\\ is missing or empty — no symbol-exclusion lists loaded.", CLR_ERROR);
        SymbolToast::show(L"No symbol files in .\\elements\\. Load or generate symbols first.");
        return;
    }

    EnableWindow(hBtnObfuscate, FALSE);
    EnableWindow(hBtnBrowse, FALSE);
    if (hBtnProject) EnableWindow(hBtnProject, FALSE);
    ShowWindow(hProgress, SW_SHOW);
    SendMessage(hProgress, PBM_SETPOS, 0, 0);
    resetLayerHits();

    g_logCollapsed = false;
    g_logAnimT = 0.0;
    ShowWindow(hBtnShowLog, SW_HIDE);
    if (hWndMain) PostMessageW(hWndMain, WM_SIZE, SIZE_RESTORED, 0);

    Lang lang = GetSelectedLang();
    RunLogInfo runLog;
    runLog.sourcePath = path;
    runLog.lang = lang;
    runLog.checkboxStates = CollectCheckboxStates();
    {
        wchar_t cb[128] = {};
        int sel = (int)SendMessage(hCmbCount, CB_GETCURSEL, 0, 0);
        if (sel >= 0) SendMessage(hCmbCount, CB_GETLBTEXT, sel, (LPARAM)cb);
        runLog.deadCodeCountSel = cb;
    }

    try {
        LogMessage(wstring(L">> target language: ") + langName(lang), CLR_INFO);

        ifstream ifs(path, ios::binary);
        if (!ifs) throw runtime_error("cannot open file");
        string utf8src((istreambuf_iterator<char>(ifs)), istreambuf_iterator<char>());
        ifs.close();
        if (utf8src.size() >= 3 &&
            (unsigned char)utf8src[0] == 0xEF &&
            (unsigned char)utf8src[1] == 0xBB &&
            (unsigned char)utf8src[2] == 0xBF)
            utf8src.erase(0, 3);

        wstring source = stringToWstring(utf8src);
        LogMessage(L"  loaded " + to_wstring(source.size()) + L" chars", CLR_TEXT_DIM);
        SendMessage(hProgress, PBM_SETPOS, 20, 0);

        // FIX 1: refuse to re-obfuscate output that already looks obfuscated.
        // Running a second pass over a previous *_Obfuscated.* pair rewrites
        // the .xaml side against the original names while the .cs side has
        // already lost them, which is the class of bug that produced the
        // broken OnMouseLeftButtonDown-style handler references.
        if (LooksAlreadyObfuscated(source)) {
            LogMessage(L"ERROR: input already looks obfuscated — obfuscate the original source, not a *_Obfuscated file.", CLR_ERROR);
            runLog.success = false;
            runLog.errorMsg = L"input already looks obfuscated";
            WriteRunLogs(runLog);
            EnableWindow(hBtnObfuscate, TRUE);
            EnableWindow(hBtnBrowse, TRUE);
            if (hBtnProject) EnableWindow(hBtnProject, TRUE);
            ShowWindow(hProgress, SW_HIDE);
            return;
        }

        if (!g_projectMode) g_defaultNameGenerator.reset();
        ObfuscationEngine engine(source, lang);
        if (lang == Lang::CSharp && !g_solutionNamespaceNames.empty()) {
            vector<wstring> solutionNamespaces(
                g_solutionNamespaceNames.begin(), g_solutionNamespaceNames.end());
            engine.addPreserveList(solutionNamespaces);
        }
        engine.excludeClassNames = (SendMessage(hChkClasses, BM_GETCHECK, 0, 0) == BST_CHECKED);
        engine.excludeControlNames = (lang == Lang::VB) && (SendMessage(hChkControls, BM_GETCHECK, 0, 0) == BST_CHECKED);
        engine.excludePublicDeclarations = (lang != Lang::Cpp) && (SendMessage(hChkPublic, BM_GETCHECK, 0, 0) == BST_CHECKED);
        if (lang == Lang::Cpp) {
            engine.preserveMacros = (SendMessage(hChkMacros, BM_GETCHECK, 0, 0) == BST_CHECKED);
            engine.preserveLabels = (SendMessage(hChkLabels, BM_GETCHECK, 0, 0) == BST_CHECKED);
            engine.preserveOperators = (SendMessage(hChkOperators, BM_GETCHECK, 0, 0) == BST_CHECKED);
            engine.preserveNamespaces = (SendMessage(hChkNamespaces, BM_GETCHECK, 0, 0) == BST_CHECKED);
            engine.preserveTypedefs = (SendMessage(hChkTypedefs, BM_GETCHECK, 0, 0) == BST_CHECKED);
            engine.preserveTemplates = (SendMessage(hChkTemplates, BM_GETCHECK, 0, 0) == BST_CHECKED);
            engine.skipPreprocessorZero = (SendMessage(hChkPrecomp, BM_GETCHECK, 0, 0) == BST_CHECKED);
        }

        if (SendMessage(hChkVWV, BM_GETCHECK, 0, 0) == BST_CHECKED) engine.setCharset(ObfuscationCharset::vwv);
        else if (SendMessage(hChkI1L, BM_GETCHECK, 0, 0) == BST_CHECKED) engine.setCharset(ObfuscationCharset::I1lL);
        else engine.setCharset(ObfuscationCharset::O0o);

        bool wantSkipExternal = (SendMessage(hChkSkipExternal, BM_GETCHECK, 0, 0) == BST_CHECKED);
        bool wantDeadCode = (SendMessage(hChkDeadCode, BM_GETCHECK, 0, 0) == BST_CHECKED);
        bool wantStrEnc = (SendMessage(hChkStrEnc, BM_GETCHECK, 0, 0) == BST_CHECKED);
        if (lang == Lang::VB) {
            engine.skipExternalMembers = wantSkipExternal;
        }
        else if (wantSkipExternal) {
            LogMessage(L"  skip: \"skip external members\" is VB.NET-only — not applied for " + wstring(langName(lang)), CLR_WARN);
        }
        engine.enableDeadCode = wantDeadCode;
        engine.deadCodeCount = wantDeadCode ? (((int)SendMessage(hCmbCount, CB_GETCURSEL, 0, 0) + 1) * 3) : 0;
        engine.mixDeadCode = wantDeadCode && (SendMessage(hChkMix, BM_GETCHECK, 0, 0) == BST_CHECKED);
        engine.enableStringEncryption = wantStrEnc;
        engine.shouldInjectDecryptModule = wantStrEnc && (SendMessage(hChkInjectDecrypt, BM_GETCHECK, 0, 0) == BST_CHECKED);
        engine.excludeAlreadyEncrypted = wantStrEnc && (SendMessage(hChkSkipEncrypted, BM_GETCHECK, 0, 0) == BST_CHECKED);
        engine.enableStringExclusion = wantStrEnc && (SendMessage(hChkStrExcl, BM_GETCHECK, 0, 0) == BST_CHECKED);
        if (engine.enableStringExclusion) engine.stringExclusionList = ParseCustomNames(hEditStrExcl);

        auto pre = engine.preScan();
        if (!pre.classNames.empty()) {
            wstring s = L"Detected classes: ";
            for (size_t i = 0; i < pre.classNames.size(); i++) { if (i) s += L", "; s += pre.classNames[i]; }
            LogMessage(s, CLR_TEXT_DIM);
        }
        if (!pre.controlNames.empty()) {
            wstring s = L"Detected controls: ";
            for (size_t i = 0; i < pre.controlNames.size(); i++) { if (i) s += L", "; s += pre.controlNames[i]; }
            LogMessage(s, CLR_TEXT_DIM);
        }
        if (!pre.publicNames.empty()) {
            wstring s = L"Detected public declarations: ";
            for (size_t i = 0; i < pre.publicNames.size(); i++) { if (i) s += L", "; s += pre.publicNames[i]; }
            LogMessage(s, CLR_TEXT_DIM);
        }
        if (SendMessage(hChkCustom, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            auto cn = ParseCustomNames();
            if (!cn.empty()) { engine.addPreserveList(cn); LogMessage(L"Preserving " + to_wstring(cn.size()) + L" custom names.", CLR_TEXT_DIM); }
        }
        if (lang == Lang::VB || lang == Lang::CSharp) {
            engine.addPreserveList({
                L"Main", L"InitializeComponent", L"Dispose", L"ToString", L"Equals", L"GetHashCode",
                L"GetType", L"MemberwiseClone", L"Finalize", L"New", L"Me", L"MyBase", L"MyClass",
                L"Value", L"Text", L"Name", L"Tag", L"Enabled", L"Visible", L"Checked", L"Selected",
                L"Items", L"Controls", L"Components", L"Add", L"AddRange", L"Clear", L"Remove",
                L"RemoveAt", L"Insert", L"Contains", L"IndexOf", L"Count", L"Length", L"Capacity",
                L"ToArray", L"ToList", L"ToDictionary", L"Select", L"Where", L"OrderBy", L"GroupBy",
                L"First", L"FirstOrDefault", L"Single", L"SingleOrDefault", L"Last", L"LastOrDefault",
                L"Any", L"All", L"Distinct", L"Skip", L"Take", L"Reverse", L"Concat", L"Union",
                L"Intersect", L"Except", L"Sum", L"Max", L"Min", L"Average",
                L"GetEnumerator", L"MoveNext", L"Current", L"Reset"
                });
        }
        else {
            engine.addPreserveList({
                L"main", L"WinMain", L"wWinMain", L"DllMain",
                L"begin", L"end", L"cbegin", L"cend", L"rbegin", L"rend",
                L"size", L"empty", L"data", L"front", L"back", L"at",
                L"push_back", L"pop_back", L"push_front", L"pop_front",
                L"insert", L"erase", L"clear", L"find", L"count", L"swap",
                L"operator", L"operator==", L"operator!=", L"operator<<", L"operator>>"
                });
        }

        XamlPairInfo xamlPair;
        if (!g_projectMode) xamlPair = PrepareXamlPairing(wstring(path), lang, engine);
        else if (lang == Lang::CSharp) {
            // Preserve names declared by sibling WPF XAML without ever rewriting the source-side XAML.
            wstring csPath(path);
            static const wstring xamlCsSuffix = L".xaml.cs";
            if (csPath.size() > xamlCsSuffix.size() &&
                toLowerW(csPath.substr(csPath.size() - xamlCsSuffix.size())) == xamlCsSuffix) {
                wstring xamlPath = csPath.substr(0, csPath.size() - 3);
                ifstream xifs(xamlPath, ios::binary);
                if (xifs) {
                    string xbytes((istreambuf_iterator<char>(xifs)), istreambuf_iterator<char>());
                    if (xbytes.size() >= 3 && (unsigned char)xbytes[0] == 0xEF &&
                        (unsigned char)xbytes[1] == 0xBB && (unsigned char)xbytes[2] == 0xBF) xbytes.erase(0, 3);
                    vector<wstring> xamlNames = ExtractXamlDeclaredNames(stringToWstring(xbytes));
                    if (!xamlNames.empty()) {
                        engine.addPreserveList(xamlNames);
                        LogMessage(L"Project XAML: preserving " + to_wstring(xamlNames.size()) + L" XAML-declared name(s).", CLR_TEXT_DIM);
                    }
                }
            }
        }
        runLog.xamlPairAttempted = xamlPair.active;

        SendMessage(hProgress, PBM_SETPOS, 40, 0);
        SetWindowText(hStatus, L"extracting identifiers...");
        if (g_projectMode) {
            engine.mergeProjectMaps(g_projectClassMap, g_projectMethodMap,
                g_projectFieldMap, g_projectCallableParamNames,
                g_projectCrossProjectFields, g_projectVariableTypes, g_projectClassMemberMap,
                g_projectMemberBindingsForCurrentFile);
        }
        engine.extractIdentifiers();
        LogMessage(L"Found " + to_wstring(engine.getLocalClasses().size()) + L" classes, " +
            to_wstring(engine.getLocalMethods().size()) + L" methods, " +
            to_wstring(engine.getLocalFields().size()) + L" fields.", CLR_TEXT_DIM);

        if (g_projectMode && g_collectingProjectMaps) {
            MergeProjectSymbolMap(g_projectClassMap, engine.getClassMap());
            MergeProjectSymbolMap(g_projectMethodMap, engine.getMethodMap());
            MergeProjectSymbolMap(g_projectFieldMap, engine.getFieldMap());
            for (const auto& kv : engine.getCallableParamNames()) {
                auto& names = g_projectCallableParamNames[kv.first];
                names.insert(kv.second.begin(), kv.second.end());
            }
            g_lastSingleFileSucceeded = !g_projectMapConflict;
            return;
        }
        if (g_projectMode && !g_collectingProjectMaps) {
            engine.mergeProjectMaps(g_projectClassMap, g_projectMethodMap,
                g_projectFieldMap, g_projectCallableParamNames,
                g_projectMode && !g_collectingProjectMaps
                ? g_projectCrossProjectFields : set<wstring>(),
                g_projectMode ? g_projectVariableTypes : map<wstring, wstring, less<>>(),
                g_projectMode ? g_projectClassMemberMap : ClassMemberRenameMap(),
                g_projectMode ? g_projectMemberBindingsForCurrentFile : CrossProjectMemberBindings());
        }

        SendMessage(hProgress, PBM_SETPOS, 70, 0);
        SetWindowText(hStatus, L"obfuscating...");
        wstring result = engine.obfuscate();

        // Project mode intentionally rewrites the copied _OBF file in place.
        // Standalone-file mode must continue writing to a separate output file.
        {
            wstring outPath = BuildObfuscatedOutputPath(wstring(path), lang);
            if (g_projectMode && !iequals(outPath, wstring(path)))
                throw runtime_error("refusing to write a project source outside the _OBF folder");
            if (!g_projectMode && iequals(outPath, wstring(path)))
                throw runtime_error("refusing to overwrite the input source file");
        }

        if (xamlPair.active) {
            runLog.xamlVerificationReport = BuildXamlVerificationReport(xamlPair.xamlOriginalText, engine);
            vector<wstring> unresolved = FindUnresolvedXamlHandlers(xamlPair.xamlOriginalText, engine);
            if (!unresolved.empty()) {
                wstring list;
                for (size_t i = 0; i < unresolved.size(); i++) { if (i) list += L", "; list += unresolved[i]; }
                runLog.xamlPairSucceeded = false;
                runLog.xamlPairError = L"handler(s) not resolved by obfuscation: " + list;
                LogMessage(L"ABORT: XAML pairing failed verification — handler(s) not resolved: " + list +
                    L" — re-run with XAML pairing = No.", CLR_ERROR);
                throw runtime_error("XAML pairing: rewrite verification failed — re-run with XAML pairing = No");
            }
        }

        if (xamlPair.active && xamlPair.rewrite) {
            bool xamlOk = RewriteXamlToMatch(xamlPair, engine);
            runLog.xamlPairSucceeded = xamlOk;
            if (xamlOk) runLog.xamlOutputPath = XamlObfuscatedOutputPath(xamlPair.xamlPath);
            else {
                runLog.xamlPairError = L"rewrite verification failed — re-run with XAML pairing set to No (preserve XAML-declared names)";
                LogMessage(L"ABORT: XAML pairing failed verification — re-run with XAML pairing = No.", CLR_ERROR);
                throw runtime_error("XAML pairing: rewrite verification failed — re-run with XAML pairing set to No");
            }
        }
        else if (xamlPair.active) {
            runLog.xamlPairSucceeded = true;
        }

        SendMessage(hProgress, PBM_SETPOS, 80, 0);

        if (engine.enableStringEncryption) {
            result = engine.encryptStringsVB(result);
            if (engine.stringEncryptionLog.empty())
                LogMessage(L"WARNING: string encryption produced 0 replacements — "
                    L"method detection failed; output NOT encrypted.", CLR_ERROR);
            else if (engine.shouldInjectDecryptModule)
                result = engine.injectDecryptModule(result);

            // Encryption call sites and the injected module are generated from the
            // same template token. Rename that token as a unit so every file gets
            // a distinct decryptor type without mismatching declarations/calls.
            result = ReplaceAllWide(result, L"mxcncbs",
                g_projectMode ? g_currentDecryptorName : wstring(L"mxcncbs"));
        }
        if (engine.enableDeadCode) {
            SetWindowText(hStatus, L"injecting dead code...");
            result = engine.injectDeadCode(result);
            SendMessage(hProgress, PBM_SETPOS, 95, 0);
        }

        wstring outPath = BuildObfuscatedOutputPath(wstring(path), lang);
        if (g_projectMode && !iequals(outPath, wstring(path)))
            throw runtime_error("refusing to write a project source outside the _OBF folder");

        if (!EnsureParentDirectoryExists(outPath)) {
            DWORD err = GetLastError();
            throw runtime_error("cannot create output directory for: " + wstringToString(outPath) +
                " (Win32 error " + to_string((unsigned long)err) + ")");
        }
        ofstream ofs(outPath.c_str(), ios::binary | ios::trunc);
        if (!ofs) {
            DWORD err = GetLastError();
            throw runtime_error("cannot create output file: " + wstringToString(outPath) +
                " (Win32 error " + to_string((unsigned long)err) + ")");
        }
        ofs << wstringToString(result); ofs.close();

        SendMessage(hProgress, PBM_SETPOS, 100, 0);
        LogMessage(L"obfuscation complete!", CLR_SUCCESS);
        LogMessage(L"output: " + outPath, CLR_INFO);

        {
            int t = g_totalLookups.load(), me = g_hitMembers.load(), ff = g_hitFreeFn.load();
            int w32 = g_hitWin32.load(), tp = g_hitThirdParty.load(), ho = g_hitHeaderOnly.load(), ne = g_hitNet.load(), ms = g_hitMiss.load();
            LogMessage(L"=== layer hit report ===", CLR_ACCENT);
            LogMessage(L"  total=" + to_wstring(t) + L" protected=" + to_wstring(me + ff + w32 + tp + ho + ne) + L" missed=" + to_wstring(ms), CLR_TEXT_DIM);
            LogMessage(L"  reserved=" + to_wstring(me) + L" freefn=" + to_wstring(ff) + L" win32=" + to_wstring(w32) +
                L" tp=" + to_wstring(tp) + L" ho=" + to_wstring(ho) + L" net=" + to_wstring(ne), CLR_INFO);
        }
        SetWindowText(hStatus, L"done.");

        if (runLog.xamlPairAttempted && !runLog.xamlPairSucceeded) {
            throw runtime_error("XAML pairing: did not succeed");
        }

        runLog.success = true;
        g_lastSingleFileSucceeded = true;
        runLog.outputPath = outPath;
        runLog.stringEncryptionDone = engine.enableStringEncryption && !engine.stringEncryptionLog.empty();
        runLog.stringPairs = engine.stringEncryptionLog;
        WriteRunLogs(runLog);
        LogMessage(L"logged: " + g_lastRunLogFolder, CLR_TEXT_DIM);

        g_logCollapsed = true;
        g_logAnimT = 0.0;
    }
    catch (const exception& ex) {
        LogMessage(L"ERROR: " + stringToWstring(ex.what()), CLR_ERROR);
        SetWindowText(hStatus, L"obfuscation failed.");

        runLog.success = false;
        runLog.errorMsg = stringToWstring(ex.what());
        WriteRunLogs(runLog);
    }
    if (!g_projectMode || !g_processingProjectFile) {
        EnableWindow(hBtnObfuscate, TRUE);
        EnableWindow(hBtnBrowse, TRUE);
        if (hBtnProject) EnableWindow(hBtnProject, TRUE);
        ShowWindow(hProgress, SW_HIDE);
    }
}

void OnObfuscateProject() {
    if (g_projectRoot.empty() || GetFileAttributesW(g_projectRoot.c_str()) == INVALID_FILE_ATTRIBUTES) {
        LogMessage(L"ERROR: select a valid project folder first.", CLR_ERROR);
        return;
    }
    if (!symbolsFolderHasFiles()) {
        LogMessage(L"ERROR: .\\elements\\ is missing or empty — no symbol-exclusion lists loaded.", CLR_ERROR);
        return;
    }

    Lang lang = GetSelectedLang();
    vector<wstring> files;
    vector<wstring> scanRoots = g_solutionProjectDirs;
    if (scanRoots.empty())
        scanRoots.push_back(g_projectProjectDir.empty() ? g_projectRoot : g_projectProjectDir);

    // Keep each project's source list separate, exactly like the original
    // single-project workflow. The solution-wide maps below are shared across
    // these groups so cross-project declarations/references stay consistent.
    vector<vector<wstring>> projectSourceGroups;
    vector<wstring> projectGroupLabels;
    set<wstring, less<>> discoveredSourcePaths;
    for (size_t projectIndex = 0; projectIndex < scanRoots.size(); ++projectIndex) {
        vector<wstring> projectFiles;
        CollectProjectSources(scanRoots[projectIndex], lang, projectFiles);
        vector<wstring> uniqueProjectFiles;
        for (const auto& projectSource : projectFiles) {
            wstring key = toLowerW(projectSource);
            if (discoveredSourcePaths.insert(key).second) {
                files.push_back(projectSource);
                uniqueProjectFiles.push_back(projectSource);
            }
        }
        if (!uniqueProjectFiles.empty()) {
            projectSourceGroups.push_back(std::move(uniqueProjectFiles));
            projectGroupLabels.push_back(projectIndex < g_solutionProjectFiles.size()
                ? g_solutionProjectFiles[projectIndex] : scanRoots[projectIndex]);
        }
    }
    if (files.empty()) {
        LogMessage(L"ERROR: no source files for the selected language were found in the selected project(s).", CLR_ERROR);
        return;
    }

    wstring root = g_projectRoot;
    while (!root.empty() && (root.back() == L'\\' || root.back() == L'/')) root.pop_back();
    // Deterministic sibling naming: Project_OBF, Project_OBF_1, Project_OBF_2...
    // Existing output folders are never overwritten.
    g_projectOutputRoot = root + L"_OBF";
    unsigned obfIndex = 1;
    while (GetFileAttributesW(g_projectOutputRoot.c_str()) != INVALID_FILE_ATTRIBUTES) {
        g_projectOutputRoot = root + L"_OBF_" + to_wstring(obfIndex++);
    }

    EnableWindow(hBtnObfuscate, FALSE);
    EnableWindow(hBtnBrowse, FALSE);
    EnableWindow(hBtnProject, FALSE);
    ShowWindow(hProgress, SW_SHOW);
    SendMessage(hProgress, PBM_SETPOS, 0, 0);
    LogMessage(L"=== PROJECT OBFUSCATION ===", CLR_ACCENT);
    LogMessage(L"Source: " + g_projectRoot, CLR_INFO);
    LogMessage(L"Projects included: " + to_wstring(
        g_solutionProjectFiles.empty() ? scanRoots.size() : g_solutionProjectFiles.size()), CLR_INFO);
    LogMessage(L"Files discovered across solution projects: " + to_wstring(files.size()), CLR_INFO);
    LogMessage(L"Single solution/project output folder: " + g_projectOutputRoot, CLR_INFO);
    for (const auto& sourceFile : files) LogMessage(L"  + " + sourceFile, CLR_TEXT_DIM);

    if (!CopyProjectTree(g_projectRoot, g_projectOutputRoot)) {
        LogMessage(L"ERROR: could not copy the project tree. Check permissions and available disk space.", CLR_ERROR);
        // Keep any partial output for inspection; never modify the source tree.
        EnableWindow(hBtnObfuscate, TRUE); EnableWindow(hBtnBrowse, TRUE); EnableWindow(hBtnProject, TRUE);
        ShowWindow(hProgress, SW_HIDE);
        return;
    }

    // From here on, every scan and transformation reads files inside _OBF.
    // The original project is used only as the source of the initial copy.
    wstring sourceRoot = g_projectRoot;
    while (!sourceRoot.empty() && (sourceRoot.back() == L'\\' || sourceRoot.back() == L'/')) sourceRoot.pop_back();
    wstring sourcePrefix = sourceRoot + L"\\";
    vector<wstring> obfuscatedFiles;
    obfuscatedFiles.reserve(files.size());
    vector<vector<wstring>> obfuscatedProjectGroups;
    obfuscatedProjectGroups.reserve(projectSourceGroups.size());
    bool copiedSourceMissing = false;
    for (const auto& sourceGroup : projectSourceGroups) {
        vector<wstring> obfuscatedGroup;
        for (const auto& sourceFile : sourceGroup) {
            if (sourceFile.size() < sourcePrefix.size() ||
                _wcsnicmp(sourceFile.c_str(), sourcePrefix.c_str(), sourcePrefix.size()) != 0) {
                LogMessage(L"ERROR: source file is outside the selected project root: " + sourceFile, CLR_ERROR);
                copiedSourceMissing = true;
                continue;
            }
            wstring relativePath = sourceFile.substr(sourcePrefix.size());
            wstring copiedFile = JoinPath(g_projectOutputRoot, relativePath);
            if (GetFileAttributesW(copiedFile.c_str()) == INVALID_FILE_ATTRIBUTES) {
                LogMessage(L"ERROR: copied source file is missing from _OBF: " + copiedFile, CLR_ERROR);
                copiedSourceMissing = true;
                continue;
            }
            obfuscatedFiles.push_back(copiedFile);
            obfuscatedGroup.push_back(copiedFile);
        }
        obfuscatedProjectGroups.push_back(std::move(obfuscatedGroup));
    }
    files.swap(obfuscatedFiles);
    if (files.empty() || copiedSourceMissing) {
        LogMessage(L"ERROR: not all discovered source files were available inside _OBF; transformation was stopped.", CLR_ERROR);
        EnableWindow(hBtnObfuscate, TRUE); EnableWindow(hBtnBrowse, TRUE); EnableWindow(hBtnProject, TRUE);
        ShowWindow(hProgress, SW_HIDE);
        return;
    }
    LogMessage(L"All source files will now be scanned and rewritten in place inside _OBF.", CLR_SUCCESS);

    size_t succeeded = 0, failed = 0;
    g_projectClassMap.clear(); g_projectMethodMap.clear(); g_projectFieldMap.clear();
    g_projectCallableParamNames.clear(); g_projectCrossProjectFields.clear();
    g_projectVariableTypes.clear(); g_projectClassMemberMap.clear(); g_projectMemberBindingsForCurrentFile.clear(); g_projectMapConflict = false;
    g_solutionNamespaceNames.clear();
    g_solutionNameGenerator.reset();
    g_activeNameGenerator = &g_solutionNameGenerator;
    g_projectDecryptorOrdinal = 0;
    g_currentDecryptorName = L"mxcncbs";
    g_processingProjectFile = true;

    // TEST-ONLY diagnostic output requested for this reproduction.
    bool crossProjectTraceOpened = false;
    g_crossProjectTraceFile.open("C:\\log.txt", ios::out | ios::trunc | ios::binary);
    crossProjectTraceOpened = g_crossProjectTraceFile.is_open();
    if (crossProjectTraceOpened) {
        CrossProjectTrace(L"CROSS-PROJECT TRACE START");
        CrossProjectTrace(L"Purpose: determine whether receiver -> declaring type -> member -> replacement can be traced.");
        CrossProjectTrace(L"If this file contains only the header, the project scan did not reach the binding stage.");
    }

    // Pass 1: scan each project independently. Maps from one project are not
    // exposed to another project, preventing unrelated same-spelling tokens
    // from being rewritten just because another project declared that name.
    // The shared generator still gives a common spelling one common replacement.
    vector<ProjectRenameMaps> perProjectMaps;
    perProjectMaps.reserve(obfuscatedProjectGroups.size());
    g_collectingProjectMaps = true;
    LogMessage(L"=== PASS 1/2: collecting project-local rename maps ===", CLR_ACCENT);
    size_t scanIndex = 0;
    for (size_t projectIndex = 0; projectIndex < obfuscatedProjectGroups.size(); ++projectIndex) {
        g_projectClassMap.clear(); g_projectMethodMap.clear(); g_projectFieldMap.clear();
        g_projectCallableParamNames.clear();
        LogMessage(L"[PROJECT SCAN] " + projectGroupLabels[projectIndex], CLR_INFO);
        for (const auto& projectFile : obfuscatedProjectGroups[projectIndex]) {
            ++scanIndex;
            wchar_t filePath[MAX_PATH * 4] = {};
            wcsncpy_s(filePath, projectFile.c_str(), _TRUNCATE);
            SetWindowText(hEditPath, filePath);
            SetWindowText(hStatus, (L"Scanning " + to_wstring(scanIndex) + L" / " + to_wstring(files.size())).c_str());
            SendMessage(hProgress, PBM_SETPOS, (WPARAM)((scanIndex * 45) / files.size()), 0);
            LogMessage(L"[SCAN " + to_wstring(scanIndex) + L"/" + to_wstring(files.size()) + L"] " + projectFile, CLR_TEXT_DIM);
            OnObfuscate();
            if (!g_lastSingleFileSucceeded || g_projectMapConflict) { ++failed; break; }
        }
        if (failed || g_projectMapConflict) break;

        ProjectRenameMaps snapshot;
        snapshot.classes = g_projectClassMap;
        snapshot.methods = g_projectMethodMap;
        snapshot.fields = g_projectFieldMap;
        snapshot.callableParams = g_projectCallableParamNames;
        perProjectMaps.push_back(std::move(snapshot));
    }
    g_collectingProjectMaps = false;

    // Build the solution symbol catalogue, then make a symbol available to
    // another project only when that identifier actually occurs in that
    // project's source text. This keeps project-only names local while still
    // allowing ordinary cross-project references to a declared symbol to be
    // rewritten with the declaration's exact replacement.
    map<wstring, wstring, less<>> solutionClasses, solutionMethods, solutionFields;
    map<wstring, set<wstring>, less<>> solutionCallableParams;
    for (const auto& pm : perProjectMaps) {
        MergeProjectSymbolMap(solutionClasses, pm.classes);
        MergeProjectSymbolMap(solutionMethods, pm.methods);
        MergeProjectSymbolMap(solutionFields, pm.fields);
        for (const auto& kv : pm.callableParams) {
            auto& names = solutionCallableParams[kv.first];
            names.insert(kv.second.begin(), kv.second.end());
        }
    }

    // Build class-owned member maps from the original source before any file is
    // transformed. A member is recorded only inside a class body and only when
    // its name is a known renameable field/property declaration. This avoids
    // treating every occurrence of a common identifier as the same member.
    ClassMemberRenameMap solutionClassMembers;
    // Type existence is independent of whether the type name itself is eligible
    // for renaming. Public/external-contract types may be deliberately preserved
    // and therefore absent from solutionClasses, while their private members can
    // still be safely renamed and referenced across projects.
    set<wstring> solutionDeclaredTypes;
    set<wstring> ambiguousShortClassNames;
    map<wstring, wstring, less<>> shortClassOwners;
    try {
        const regex namespaceDeclRe(R"RX(\bnamespace\s+([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)\s*(?:;|\{))RX");
        const regex classDeclRe(R"RX(\b(?:class|struct|interface|enum|record)\s+([A-Za-z_]\w*)[^{};]*\{)RX");
        const regex propertyDeclRe(R"RX(\b[A-Za-z_][\w\.<>,\[\]?]*\s+([A-Za-z_]\w*)\s*\{\s*(?:(?:public|private|protected|internal)\s+)?(?:get|set|init)\b)RX");
        const regex fieldDeclRe(R"RX(\b(?:(?:public|private|protected|internal|static|readonly|volatile|new|const|partial|required)\s+)*[A-Za-z_][\w\.<>,\[\]?*&:]*\s+([A-Za-z_]\w*)\s*(?:=|;|,))RX");
        for (size_t owner = 0; owner < perProjectMaps.size(); ++owner) {
            const auto& ownerFields = perProjectMaps[owner].fields;
            for (const auto& projectFile : obfuscatedProjectGroups[owner]) {
                ifstream in(projectFile.c_str(), ios::binary);
                if (!in) continue;
                string bytes((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
                if (bytes.size() >= 3 && (unsigned char)bytes[0] == 0xEF &&
                    (unsigned char)bytes[1] == 0xBB && (unsigned char)bytes[2] == 0xBF) bytes.erase(0, 3);
                wstring namespaceName;
                smatch nsMatch;
                if (regex_search(bytes, nsMatch, namespaceDeclRe))
                    namespaceName = stringToWstring(nsMatch[1].str());
                smatch cm;
                string::const_iterator scan = bytes.cbegin();
                while (regex_search(scan, bytes.cend(), cm, classDeclRe)) {
                    string className = cm[1].str();
                    size_t openPos = (size_t)(cm[0].second - bytes.cbegin()) - 1;
                    int depth = 1;
                    size_t endPos = openPos + 1;
                    for (; endPos < bytes.size() && depth > 0; ++endPos) {
                        if (bytes[endPos] == '{') ++depth;
                        else if (bytes[endPos] == '}') --depth;
                    }
                    if (depth != 0) break;
                    string body = bytes.substr(openPos + 1, endPos - openPos - 2);
                    wstring shortClassName = stringToWstring(className);
                    wstring qualifiedClassName = namespaceName.empty()
                        ? shortClassName : namespaceName + L"." + shortClassName;
                    solutionDeclaredTypes.insert(shortClassName);
                    solutionDeclaredTypes.insert(qualifiedClassName);
                    auto& members = solutionClassMembers[qualifiedClassName];
                    auto isDirectClassMember = [&](size_t position) {
                        int nestedDepth = 0;
                        for (size_t k = 0; k < position; ++k) {
                            if (body[k] == '{') ++nestedDepth;
                            else if (body[k] == '}') --nestedDepth;
                        }
                        return nestedDepth == 0;
                        };
                    smatch mm;
                    string::const_iterator memberScan = body.cbegin();
                    while (regex_search(memberScan, body.cend(), mm, propertyDeclRe)) {
                        size_t matchPos = (size_t)(mm[0].first - body.cbegin());
                        if (isDirectClassMember(matchPos)) {
                            wstring memberName = stringToWstring(mm[1].str());
                            auto replacement = ownerFields.find(memberName);
                            if (replacement != ownerFields.end()) members[memberName] = replacement->second;
                        }
                        memberScan = mm.suffix().first;
                    }
                    memberScan = body.cbegin();
                    while (regex_search(memberScan, body.cend(), mm, fieldDeclRe)) {
                        size_t matchPos = (size_t)(mm[0].first - body.cbegin());
                        if (isDirectClassMember(matchPos)) {
                            wstring memberName = stringToWstring(mm[1].str());
                            auto replacement = ownerFields.find(memberName);
                            if (replacement != ownerFields.end()) members[memberName] = replacement->second;
                        }
                        memberScan = mm.suffix().first;
                    }
                    // Also keep an unqualified alias only while it is unique
                    // across the solution. If two namespaces define the same
                    // short class name, never guess which member map to use.
                    if (!ambiguousShortClassNames.count(shortClassName)) {
                        auto shortIt = solutionClassMembers.find(shortClassName);
                        if (shortIt == solutionClassMembers.end()) {
                            solutionClassMembers.emplace(shortClassName, members);
                            shortClassOwners[shortClassName] = qualifiedClassName;
                        }
                        else if (shortClassOwners[shortClassName] == qualifiedClassName) {
                            // Partial class declarations in separate files add
                            // members to the same logical type; refresh its alias.
                            shortIt->second = members;
                        }
                        else {
                            solutionClassMembers.erase(shortIt);
                            shortClassOwners.erase(shortClassName);
                            ambiguousShortClassNames.insert(shortClassName);
                        }
                    }
                    // Continue just after the class header's opening brace so
                    // nested class declarations are indexed independently too.
                    scan = cm.suffix().first;
                }
            }
        }
    }
    catch (const regex_error&) {
        LogMessage(L"WARN: class-owned member indexing failed; legacy member tracking remains enabled", CLR_WARN);
    }

    // Build stable per-run identities for every discovered declaration.
    // Project and category are part of the identity to avoid conflating
    // same-spelled types, methods and fields in different project groups.
    g_solutionSymbolRegistry.clear();
    auto registerDeclarations = [&](const map<wstring, wstring, less<>>& symbols,
        const wstring& kind, const wstring& projectLabel) {
            for (const auto& kv : symbols) {
                SolutionSymbolRecord record;
                record.kind = kind;
                record.originalName = kv.first;
                record.replacementName = kv.second;
                record.declaringProject = projectLabel;
                record.id = kind + L"|" + projectLabel + L"|" + kv.first;
                g_solutionSymbolRegistry.push_back(std::move(record));
            }
        };
    for (size_t owner = 0; owner < perProjectMaps.size(); ++owner) {
        const auto& pm = perProjectMaps[owner];
        const wstring ownerLabel = owner < projectGroupLabels.size()
            ? projectGroupLabels[owner] : to_wstring(owner);
        registerDeclarations(pm.classes, L"type", ownerLabel);
        registerDeclarations(pm.methods, L"method", ownerLabel);
        registerDeclarations(pm.fields, L"field/property", ownerLabel);
        for (const auto& callable : pm.callableParams) {
            for (const auto& parameterName : callable.second) {
                SolutionSymbolRecord record;
                record.kind = L"callable-parameter";
                record.originalName = parameterName;
                record.declaringProject = ownerLabel;
                record.id = L"callable-parameter|" + ownerLabel + L"|" +
                    callable.first + L"|" + parameterName;
                g_solutionSymbolRegistry.push_back(std::move(record));
            }
        }
    }

    auto isIdentifierChar = [](wchar_t c) {
        return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
            (c >= L'0' && c <= L'9') || c == L'_' || c >= 0x80;
        };
    auto containsIdentifier = [&](const wstring& sourceText, const wstring& name) {
        if (name.empty()) return false;
        size_t pos = 0;
        while ((pos = sourceText.find(name, pos)) != wstring::npos) {
            bool leftBoundary = pos == 0 || !isIdentifierChar(sourceText[pos - 1]);
            size_t after = pos + name.size();
            bool rightBoundary = after >= sourceText.size() || !isIdentifierChar(sourceText[after]);
            if (leftBoundary && rightBoundary) return true;
            pos = after;
        }
        return false;
        };

    for (size_t projectIndex = 0; projectIndex < perProjectMaps.size(); ++projectIndex) {
        vector<pair<wstring, wstring>> projectTexts;
        for (const auto& projectFile : obfuscatedProjectGroups[projectIndex]) {
            ifstream sourceIn(projectFile.c_str(), ios::binary);
            if (!sourceIn) continue;
            string bytes((istreambuf_iterator<char>(sourceIn)), istreambuf_iterator<char>());
            if (bytes.size() >= 3 && (unsigned char)bytes[0] == 0xEF &&
                (unsigned char)bytes[1] == 0xBB && (unsigned char)bytes[2] == 0xBF)
                bytes.erase(0, 3);
            projectTexts.emplace_back(projectFile, stringToWstring(bytes));
        }
        auto appearsInProject = [&](const wstring& name) {
            for (const auto& sourceEntry : projectTexts)
                if (containsIdentifier(sourceEntry.second, name)) return true;
            return false;
            };

        // Index candidate use sites by source file and project. This lexical
        // index can include comments/literals and cannot disambiguate overloads
        // or shadowed identifiers; it is used for diagnostics and auditability.
        const wstring currentProjectLabel = projectIndex < projectGroupLabels.size()
            ? projectGroupLabels[projectIndex] : to_wstring(projectIndex);
        for (auto& symbol : g_solutionSymbolRegistry) {
            bool referenced = false;
            for (const auto& sourceEntry : projectTexts) {
                if (containsIdentifier(sourceEntry.second, symbol.originalName)) {
                    symbol.referenceFiles.push_back(sourceEntry.first);
                    referenced = true;
                }
            }
            if (referenced)
                symbol.referenceProjects.push_back(currentProjectLabel);
        }

        auto& localClasses = perProjectMaps[projectIndex].classes;
        auto& localMethods = perProjectMaps[projectIndex].methods;
        auto& localFields = perProjectMaps[projectIndex].fields;
        auto registryTracksUse = [&](const wstring& kind, const wstring& name) {
            for (const auto& symbol : g_solutionSymbolRegistry) {
                if (symbol.kind != kind || symbol.originalName != name || symbol.referenceFiles.empty())
                    continue;
                if (std::find(symbol.referenceProjects.begin(), symbol.referenceProjects.end(),
                    currentProjectLabel) != symbol.referenceProjects.end()) return true;
            }
            return false;
            };
        set<wstring> declaredHereFields;
        for (const auto& kv : localFields) declaredHereFields.insert(kv.first);
        auto addReferencedSymbols = [&](map<wstring, wstring, less<>>& local,
            const map<wstring, wstring, less<>>& solution,
            const map<wstring, wstring, less<>>& otherA,
            const map<wstring, wstring, less<>>& otherB,
            const wstring& symbolKind) {
                for (const auto& kv : solution) {
                    // The solution registry now decides whether a declaration
                    // has candidate uses in this project. This keeps declaration
                    // ownership and use-file indexing connected to map import.
                    // Same-spelling symbols in another category remain isolated.
                    // The registry is an audit/index layer, not the sole authority
                    // for importing a cross-project member. Fall back to a
                    // project-wide identifier-boundary search for fields/properties
                    // in case the registry's file inventory missed a use site.
                    // The rewrite stage still requires member access and protects
                    // receivers known to be external.
                    const bool hasCandidateUse = registryTracksUse(symbolKind, kv.first) ||
                        (symbolKind == L"field/property" && appearsInProject(kv.first));
                    if (!local.count(kv.first) && !otherA.count(kv.first) &&
                        !otherB.count(kv.first) && hasCandidateUse)
                        local.emplace(kv.first, kv.second);
                }
            };
        addReferencedSymbols(localClasses, solutionClasses, localMethods, localFields, L"type");
        addReferencedSymbols(localMethods, solutionMethods, localClasses, localFields, L"method");
        addReferencedSymbols(localFields, solutionFields, localClasses, localMethods, L"field/property");
        for (const auto& kv : localFields) {
            if (!declaredHereFields.count(kv.first))
                perProjectMaps[projectIndex].crossProjectFields.insert(kv.first);
        }

        // Index typed receiver variables across the whole project, not only the
        // current source file. Match both original and replacement type names so
        // a public member use can still be associated with its declaring project
        // when the receiver declaration has already been renamed in a sibling
        // file (for example, ObfuscationSettings.RandomStrings).
        try {
            // Find declared receiver variables throughout every source file in
            // this project, including fields declared inside a different class.
            // Match common C# modifiers, namespace-qualified types, nullable and
            // array types, and generic type spellings. Only types resolving to a
            // source-declared solution type are retained, so framework receivers are not guessed.
            const regex typedVariableRe(
                R"RX(\b(?:(?:public|private|protected|internal|static|readonly|volatile|new|const|partial|required|file)\s+)*((?:global::)?[A-Za-z_]\w*(?:\.[A-Za-z_]\w*|::[A-Za-z_]\w*)*(?:<[^;={}]+>)?(?:\?|\[\])*)\s+(@?[A-Za-z_]\w*)\s*[;=,\x29])RX"
            );
            auto normalizeKnownType = [&](wstring typeName) {
                if (typeName.rfind(L"global::", 0) == 0) typeName.erase(0, 8);
                size_t generic = typeName.find(L'<');
                if (generic != wstring::npos) typeName.erase(generic);
                while (!typeName.empty() && (typeName.back() == L'?' || typeName.back() == L']' ||
                    typeName.back() == L'[' || iswspace(typeName.back()))) typeName.pop_back();
                size_t dot = typeName.find_last_of(L".:");
                if (dot != wstring::npos) typeName = typeName.substr(dot + 1);
                return typeName;
                };
            auto isSolutionProjectType = [&](const wstring& candidate) {
                // Type existence must not depend on rename eligibility. The
                // solutionClasses map contains only types whose names are
                // renamed; deliberately preserved types still own members that
                // may be eligible for renaming and cross-project binding.
                if (solutionDeclaredTypes.count(candidate)) return true;
                if (solutionClasses.count(candidate)) return true;
                // Also accept replacement spellings for renamed types.
                for (const auto& typeEntry : solutionClasses)
                    if (typeEntry.second == candidate) return true;
                return false;
                };

            // Extra one-run diagnostics: distinguish a declaration-regex miss
            // from a declaration whose type is absent from the source type index.
            size_t typedDeclarationMatches = 0;
            size_t typedKnownProjectTypes = 0;
            CrossProjectTrace(L"  TYPE MAP: renameable class entries=" + to_wstring(solutionClasses.size()) +
                L"; declared source types=" + to_wstring(solutionDeclaredTypes.size()) +
                L"; ObfuscationSettings declared=" +
                wstring(solutionDeclaredTypes.count(L"ObfuscationSettings") ? L"YES" : L"NO") +
                L"; ObfuscationSettings rename-map key=" +
                wstring(solutionClasses.count(L"ObfuscationSettings") ? L"YES" : L"NO"));
            for (const auto& typeEntry : solutionClasses) {
                if (typeEntry.first.find(L"ObfuscationSettings") != wstring::npos ||
                    typeEntry.second.find(L"ObfuscationSettings") != wstring::npos) {
                    CrossProjectTrace(L"  TYPE MAP ENTRY: " + typeEntry.first + L" -> " + typeEntry.second);
                }
            }
            for (const auto& sourceEntry : projectTexts) {
                const wstring& sourceWide = sourceEntry.second;
                size_t lineStart = 0;
                while (lineStart < sourceWide.size()) {
                    size_t lineEnd = sourceWide.find(L'\n', lineStart);
                    if (lineEnd == wstring::npos) lineEnd = sourceWide.size();
                    wstring line = sourceWide.substr(lineStart, lineEnd - lineStart);
                    if (line.find(L"_obfuscationSettings") != wstring::npos) {
                        if (line.size() > 700) line.resize(700);
                        CrossProjectTrace(L"  RECEIVER SOURCE LINE [" + sourceEntry.first + L"]: " + line);
                    }
                    lineStart = lineEnd + 1;
                }

                string sourceUtf8 = wstringToString(sourceWide);
                smatch typeMatch;
                string::const_iterator scan = sourceUtf8.cbegin();
                while (regex_search(scan, sourceUtf8.cend(), typeMatch, typedVariableRe)) {
                    ++typedDeclarationMatches;
                    wstring declaredType = stringToWstring(typeMatch[1].str());
                    wstring variableName = stringToWstring(typeMatch[2].str());
                    wstring bareType = normalizeKnownType(declaredType);
                    const bool knownProjectType = isSolutionProjectType(bareType);
                    if (variableName.find(L"obfuscationSettings") != wstring::npos ||
                        declaredType.find(L"ObfuscationSettings") != wstring::npos) {
                        CrossProjectTrace(L"  TYPED DECLARATION MATCH: file=" + sourceEntry.first +
                            L"; type=" + declaredType + L"; variable=" + variableName +
                            L"; normalizedType=" + bareType +
                            L"; solutionType=" + (knownProjectType ? wstring(L"YES") : wstring(L"NO")));
                    }
                    if (!variableName.empty() && knownProjectType) {
                        ++typedKnownProjectTypes;
                        auto inserted = perProjectMaps[projectIndex].variableTypes.emplace(variableName, declaredType);
                        if (!inserted.second && inserted.first->second != declaredType)
                            inserted.first->second.clear(); // ambiguous: do not guess
                    }
                    scan = typeMatch.suffix().first;
                }
            }
            CrossProjectTrace(L"  DECLARATION SCAN COUNTS: regexMatches=" + to_wstring(typedDeclarationMatches) +
                L"; knownSolutionTypes=" + to_wstring(typedKnownProjectTypes));
            for (auto it = perProjectMaps[projectIndex].variableTypes.begin();
                it != perProjectMaps[projectIndex].variableTypes.end();) {
                if (it->second.empty()) it = perProjectMaps[projectIndex].variableTypes.erase(it);
                else ++it;
            }

            CrossProjectTrace(L"PROJECT: " + currentProjectLabel);
            // Focused probe for the exact regression reported in this test.
            bool probeTypeSeen = false, probeReceiverSeen = false, probeMemberSeen = false;
            for (const auto& sourceEntry : projectTexts) {
                const wstring& probeText = sourceEntry.second;
                if (probeText.find(L"ObfuscationSettings") != wstring::npos) { probeTypeSeen = true; CrossProjectTrace(L"  PROBE type spelling 'ObfuscationSettings' appears in: " + sourceEntry.first); }
                if (probeText.find(L"_obfuscationSettings") != wstring::npos) { probeReceiverSeen = true; CrossProjectTrace(L"  PROBE receiver spelling '_obfuscationSettings' appears in: " + sourceEntry.first); }
                if (probeText.find(L"RandomStrings") != wstring::npos) { probeMemberSeen = true; CrossProjectTrace(L"  PROBE member spelling 'RandomStrings' appears in: " + sourceEntry.first); }
            }
            CrossProjectTrace(L"  PROBE presence: type=" + wstring(probeTypeSeen ? L"YES" : L"NO") + L", receiver=" + wstring(probeReceiverSeen ? L"YES" : L"NO") + L", member=" + wstring(probeMemberSeen ? L"YES" : L"NO"));
            CrossProjectTrace(L"  typed receiver variables recognized: " + to_wstring(perProjectMaps[projectIndex].variableTypes.size()));
            for (const auto& receiver : perProjectMaps[projectIndex].variableTypes) {
                CrossProjectTrace(L"  RECEIVER: " + receiver.first + L" : " + receiver.second);
            }

            // Build explicit, file-aware receiver/member bindings. Receiver
            // declarations may live in a different source file (for example,
            // partial classes or a field declared in a sibling file), so use
            // the already-collected project-wide receiver schema and emit a
            // separate binding for each file containing the qualified use.
            // Conflicting receiver types were removed from variableTypes above;
            // therefore this remains fail-closed instead of guessing.
            const regex qualifiedMemberUseRe(R"RX(\b(@?[A-Za-z_]\w*)\s*\.\s*(@?[A-Za-z_]\w*)\b)RX");
            auto cleanIdentifier = [](wstring value) {
                if (!value.empty() && value[0] == L'@') value.erase(value.begin());
                return value;
                };
            auto normalizeBindingType = [&](wstring value) {
                if (value.rfind(L"global::", 0) == 0) value.erase(0, 8);
                size_t generic = value.find(L'<');
                if (generic != wstring::npos) value.erase(generic);
                while (!value.empty() && (value.back() == L'?' || value.back() == L']' ||
                    value.back() == L'[' || iswspace(value.back()))) value.pop_back();
                return value;
                };
            auto samePath = [](wstring a, wstring b) {
                auto normalize = [](wstring& value) {
                    for (auto& ch : value) if (ch == L'/') ch = L'\\';
                    while (value.size() > 3 && value.back() == L'\\') value.pop_back();
                    value = toLowerW(value);
                    };
                normalize(a); normalize(b); return a == b;
                };
            for (const auto& sourceEntry : projectTexts) {
                const string sourceUtf8 = wstringToString(sourceEntry.second);
                for (const auto& receiverEntry : perProjectMaps[projectIndex].variableTypes) {
                    const wstring receiverName = cleanIdentifier(receiverEntry.first);
                    const wstring declaredType = receiverEntry.second;
                    const wstring normalizedType = normalizeBindingType(declaredType);
                    size_t lastSep = normalizedType.find_last_of(L".:");
                    const wstring shortType = lastSep == wstring::npos
                        ? normalizedType : normalizedType.substr(lastSep + 1);
                    if (receiverName.empty() || ambiguousShortClassNames.count(shortType)) continue;

                    auto ownerMembers = solutionClassMembers.find(normalizedType);
                    if (ownerMembers == solutionClassMembers.end())
                        ownerMembers = solutionClassMembers.find(shortType);
                    if (ownerMembers == solutionClassMembers.end()) {
                        CrossProjectTrace(L"  NO OWNER MEMBER MAP: receiver=" + receiverName + L", declaredType=" + declaredType + L", normalizedType=" + normalizedType + L", shortType=" + shortType + L". Reason: declaring type was not found in solutionClassMembers.");
                        continue;
                    }
                    CrossProjectTrace(L"  OWNER MAP FOUND: receiver=" + receiverName + L", type=" + normalizedType + L", memberCount=" + to_wstring(ownerMembers->second.size()));

                    smatch useMatch;
                    string::const_iterator useScan = sourceUtf8.cbegin();
                    while (regex_search(useScan, sourceUtf8.cend(), useMatch, qualifiedMemberUseRe)) {
                        const wstring useReceiver = cleanIdentifier(stringToWstring(useMatch[1].str()));
                        const wstring useMember = cleanIdentifier(stringToWstring(useMatch[2].str()));
                        if (useReceiver == receiverName) {
                            auto member = ownerMembers->second.find(useMember);
                            if (member == ownerMembers->second.end()) {
                                CrossProjectTrace(L"  MEMBER NOT IN OWNER MAP: file=" + sourceEntry.first + L"; receiver=" + receiverName + L"; type=" + normalizedType + L"; member=" + useMember + L". Reason: member was not present in the declaring type's collected rename map.");
                            }
                            if (member != ownerMembers->second.end()) {
                                CrossProjectMemberBinding binding;
                                binding.referenceFile = sourceEntry.first;
                                binding.receiverName = receiverName;
                                binding.receiverType = declaredType;
                                binding.declaringType = normalizedType;
                                binding.originalMember = useMember;
                                binding.replacementMember = member->second;
                                auto duplicate = std::find_if(perProjectMaps[projectIndex].memberBindings.begin(),
                                    perProjectMaps[projectIndex].memberBindings.end(), [&](const CrossProjectMemberBinding& existing) {
                                        return samePath(existing.referenceFile, binding.referenceFile) &&
                                            existing.receiverName == binding.receiverName &&
                                            existing.originalMember == binding.originalMember;
                                    });
                                if (duplicate == perProjectMaps[projectIndex].memberBindings.end()) {
                                    CrossProjectTrace(L"  TRACE SUCCESS: file=" + binding.referenceFile + L"; receiver=" + binding.receiverName + L"; type=" + binding.declaringType + L"; member=" + binding.originalMember + L" -> " + binding.replacementMember);
                                    perProjectMaps[projectIndex].memberBindings.push_back(std::move(binding));
                                }
                            }
                        }
                        useScan = useMatch.suffix().first;
                    }
                }
            }

        }
        catch (const regex_error& e) {
            CrossProjectTrace(L"TRACE FAILED: regex_error while indexing project " + currentProjectLabel + L"; reason=" + stringToWstring(e.what()));
            LogMessage(L"WARN: solution-wide receiver type indexing failed for project " + currentProjectLabel, CLR_WARN);
        }
        catch (const std::exception& e) {
            CrossProjectTrace(L"TRACE FAILED: exception while indexing project " + currentProjectLabel + L"; reason=" + stringToWstring(e.what()));
            LogMessage(L"WARN: solution-wide receiver type indexing failed for project " + currentProjectLabel, CLR_WARN);
        }

        for (const auto& kv : solutionCallableParams) {
            bool trackedUse = false;
            for (const auto& symbol : g_solutionSymbolRegistry) {
                if (symbol.kind == L"callable-parameter" && symbol.originalName == kv.first &&
                    !symbol.referenceFiles.empty() &&
                    std::find(symbol.referenceProjects.begin(), symbol.referenceProjects.end(),
                        currentProjectLabel) != symbol.referenceProjects.end()) {
                    trackedUse = true;
                    break;
                }
            }
            if (trackedUse || appearsInProject(kv.first)) {
                auto& names = perProjectMaps[projectIndex].callableParams[kv.first];
                names.insert(kv.second.begin(), kv.second.end());
            }
        }
    }

    // Check obfuscated-name collisions within each project, not across
    // unrelated projects (which are separate compilation units).
    for (const auto& projectMaps : perProjectMaps) {
        map<wstring, wstring, less<>> projectTargets;
        auto checkTargets = [&](const map<wstring, wstring, less<>>& symbols) {
            for (const auto& kv : symbols) {
                wstring target = toLowerW(kv.second);
                auto it = projectTargets.find(target);
                if (it != projectTargets.end() && it->second != kv.first) g_projectMapConflict = true;
                else projectTargets.emplace(target, kv.first);
            }
            };
        checkTargets(projectMaps.classes);
        checkTargets(projectMaps.methods);
        checkTargets(projectMaps.fields);
    }

    if (failed == 0 && !g_projectMapConflict && perProjectMaps.size() == obfuscatedProjectGroups.size()) {
        size_t totalClasses = 0, totalMethods = 0, totalFields = 0, totalCallable = 0;
        for (const auto& pm : perProjectMaps) {
            totalClasses += pm.classes.size();
            totalMethods += pm.methods.size();
            totalFields += pm.fields.size();
            totalCallable += pm.callableParams.size();
        }
        LogMessage(L"Project-local maps collected: classes=" + to_wstring(totalClasses) +
            L", methods=" + to_wstring(totalMethods) +
            L", fields=" + to_wstring(totalFields) +
            L", callable signatures=" + to_wstring(totalCallable), CLR_INFO);
        size_t indexedReceiverTypes = 0;
        for (const auto& pm : perProjectMaps) indexedReceiverTypes += pm.variableTypes.size();
        LogMessage(L"Solution-wide typed receiver index: " + to_wstring(indexedReceiverTypes) +
            L" project-typed variables available across sibling files.", CLR_INFO);
        size_t explicitMemberBindings = 0;
        for (const auto& pm : perProjectMaps) explicitMemberBindings += pm.memberBindings.size();
        LogMessage(L"Advanced cross-project member bindings: " + to_wstring(explicitMemberBindings) +
            L" file-scoped receiver/type/member relationships indexed.", CLR_INFO);
        size_t indexedUseFiles = 0;
        for (const auto& symbol : g_solutionSymbolRegistry)
            indexedUseFiles += symbol.referenceFiles.size();
        LogMessage(L"Solution symbol registry: " + to_wstring(g_solutionSymbolRegistry.size()) +
            L" declaration identities, " + to_wstring(indexedUseFiles) +
            L" lexical use-file links indexed.", CLR_INFO);

        // Pass 2: transform one project at a time with only that project's
        // declarations/references. Common original names use the same solution-
        // wide generator assignment; project-exclusive names remain local.
        LogMessage(L"=== PASS 2/2: obfuscating projects independently ===", CLR_ACCENT);
        size_t transformIndex = 0;
        for (size_t projectIndex = 0; projectIndex < obfuscatedProjectGroups.size(); ++projectIndex) {
            const auto& projectMaps = perProjectMaps[projectIndex];
            g_projectClassMap = projectMaps.classes;
            g_projectMethodMap = projectMaps.methods;
            g_projectFieldMap = projectMaps.fields;
            g_projectCallableParamNames = projectMaps.callableParams;
            g_projectCrossProjectFields = projectMaps.crossProjectFields;
            g_projectVariableTypes = projectMaps.variableTypes;
            // All projects receive the solution's class-owned member catalogue;
            // receiver type identity decides which class's member map is used.
            g_projectClassMemberMap = solutionClassMembers;
            LogMessage(L"[PROJECT OBFUSCATION] " + projectGroupLabels[projectIndex], CLR_INFO);
            for (const auto& projectFile : obfuscatedProjectGroups[projectIndex]) {
                ++transformIndex;
                g_currentDecryptorName = NextProjectDecryptorName();
                wchar_t filePath[MAX_PATH * 4] = {};
                wcsncpy_s(filePath, projectFile.c_str(), _TRUNCATE);
                SetWindowText(hEditPath, filePath);
                SetWindowText(hStatus, (L"Transforming " + to_wstring(transformIndex) + L" / " + to_wstring(files.size())).c_str());
                SendMessage(hProgress, PBM_SETPOS, 45 + (WPARAM)((transformIndex * 55) / files.size()), 0);
                LogMessage(L"[OBFUSCATE " + to_wstring(transformIndex) + L"/" + to_wstring(files.size()) + L"] " + projectFile +
                    L" (decryptor: " + g_currentDecryptorName + L")", CLR_INFO);
                g_projectMemberBindingsForCurrentFile.clear();
                auto sameBindingPath = [](wstring a, wstring b) {
                    auto normalize = [](wstring& value) {
                        for (auto& ch : value) if (ch == L'/') ch = L'\\';
                        value = toLowerW(value);
                        };
                    normalize(a); normalize(b); return a == b;
                    };
                for (const auto& binding : projectMaps.memberBindings)
                    if (sameBindingPath(binding.referenceFile, projectFile))
                        g_projectMemberBindingsForCurrentFile.push_back(binding);
                OnObfuscate();
                if (g_lastSingleFileSucceeded) ++succeeded;
                else ++failed;
            }
        }
    }
    else {
        LogMessage(g_projectMapConflict
            ? L"ERROR: conflicting rename-map entries were detected within a project. Transformation aborted to avoid inconsistent names."
            : L"ERROR: project scan failed. Transformation aborted because the project-local maps are incomplete.", CLR_ERROR);
    }
    g_collectingProjectMaps = false;
    CrossProjectTrace(L"CROSS-PROJECT TRACE END");
    bool traceWriteFailed = g_crossProjectTraceFile.is_open() && g_crossProjectTraceFile.fail();
    if (g_crossProjectTraceFile.is_open()) {
        g_crossProjectTraceFile.flush();
        traceWriteFailed = traceWriteFailed || g_crossProjectTraceFile.fail();
        g_crossProjectTraceFile.close();
    }

    // Verify the expected file on disk and tell the user explicitly.
    WIN32_FILE_ATTRIBUTE_DATA traceFileInfo = {};
    const wchar_t* tracePath = L"C:\\log.txt";
    if (crossProjectTraceOpened && GetFileAttributesExW(tracePath, GetFileExInfoStandard, &traceFileInfo)) {
        ULARGE_INTEGER traceBytes = {};
        traceBytes.HighPart = traceFileInfo.nFileSizeHigh;
        traceBytes.LowPart = traceFileInfo.nFileSizeLow;
        wstring traceNotice = L"Cross-project diagnostic log was found at:\nC:\\log.txt\n\nFile size: " + to_wstring(traceBytes.QuadPart) + L" bytes.";
        if (traceWriteFailed)
            traceNotice += L"\n\nWARNING: A write/flush error was detected. The file may be incomplete.";
        else
            traceNotice += L"\n\nThe log file was successfully written and verified.";
        MessageBoxW(hWndMain, traceNotice.c_str(), L"Diagnostic log status", MB_OK | (traceWriteFailed ? MB_ICONWARNING : MB_ICONINFORMATION));
    }
    else {
        DWORD verifyError = GetLastError();
        wstring traceNotice = L"The diagnostic log was NOT successfully saved to:\nC:\\log.txt\n\nCheck whether the application has permission to write to the root of C:.\nWindows verification error: " + to_wstring(verifyError);
        if (!crossProjectTraceOpened)
            traceNotice += L"\n\nThe log file could not be opened for writing at the start of the test.";
        else
            traceNotice += L"\n\nThe log stream opened, but the expected file could not be verified after writing.";
        MessageBoxW(hWndMain, traceNotice.c_str(), L"Diagnostic log not saved", MB_OK | MB_ICONERROR);
    }

    g_processingProjectFile = false;
    g_activeNameGenerator = &g_defaultNameGenerator;
    SetWindowText(hEditPath, g_projectFilePath.empty() ? g_projectRoot.c_str() : g_projectFilePath.c_str());
    SendMessage(hProgress, PBM_SETPOS, 100, 0);
    LogMessage(L"=== PROJECT SUMMARY ===", CLR_ACCENT);
    LogMessage(L"Succeeded: " + to_wstring(succeeded) + L" / " + to_wstring(files.size()), succeeded == files.size() ? CLR_SUCCESS : CLR_WARN);
    LogMessage(L"Failed: " + to_wstring(failed), failed ? CLR_ERROR : CLR_SUCCESS);
    LogMessage(L"Obfuscated project (rewritten in place): " + g_projectOutputRoot, CLR_INFO);
    if (failed == 0) SetWindowText(hStatus, L"project processing complete");
    else SetWindowText(hStatus, L"project processing completed with errors");
    EnableWindow(hBtnObfuscate, TRUE);
    EnableWindow(hBtnBrowse, TRUE);
    EnableWindow(hBtnProject, TRUE);
    ShowWindow(hProgress, SW_HIDE);
}

// ============================================================================
// CUSTOM BUTTONS
// ============================================================================
#define BTN_BROWSE_CLASS  L"CardBrowseBtn"
#define BTN_ACTION_CLASS  L"CardActionBtn"
#define BTN_SEG_CLASS     L"CardSegBtn"

struct BtnState {
    bool hovered = false;
    bool pressed = false;
    bool tracking = false;
};

static void PaintRoundedRect(HDC hdc, RECT rc, int radius, COLORREF fill, COLORREF border, int borderW) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, borderW, border);
    HGDIOBJ oldBr = SelectObject(hdc, br);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);
}

static void PaintRoundedGradientRect(HDC hdc, RECT rc, int radius, COLORREF top, COLORREF bottom, COLORREF border, int borderW) {
    HRGN rgn = CreateRoundRectRgn(rc.left, rc.top, rc.right + 1, rc.bottom + 1, radius * 2, radius * 2);
    HRGN oldClip = CreateRectRgn(0, 0, 0, 0);
    int hadOldClip = GetClipRgn(hdc, oldClip);
    SelectClipRgn(hdc, rgn);

    TRIVERTEX vert[2];
    vert[0].x = rc.left;  vert[0].y = rc.top;
    vert[0].Red = (COLOR16)(GetRValue(top) << 8); vert[0].Green = (COLOR16)(GetGValue(top) << 8);
    vert[0].Blue = (COLOR16)(GetBValue(top) << 8); vert[0].Alpha = 0;
    vert[1].x = rc.right; vert[1].y = rc.bottom;
    vert[1].Red = (COLOR16)(GetRValue(bottom) << 8); vert[1].Green = (COLOR16)(GetGValue(bottom) << 8);
    vert[1].Blue = (COLOR16)(GetBValue(bottom) << 8); vert[1].Alpha = 0;
    GRADIENT_RECT gRect = { 0, 1 };
    GradientFill(hdc, vert, 2, &gRect, 1, GRADIENT_FILL_RECT_V);

    SelectClipRgn(hdc, hadOldClip == 1 ? oldClip : nullptr);
    DeleteObject(oldClip);
    DeleteObject(rgn);

    HPEN pen = CreatePen(PS_SOLID, borderW, border);
    HGDIOBJ oldBr = SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}

static COLORREF LerpColor(COLORREF a, COLORREF b, double t) {
    if (t < 0) t = 0; if (t > 1) t = 1;
    int r = (int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t);
    int g = (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t);
    int bl = (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t);
    return RGB(r, g, bl);
}

static void PaintGlowRing(HDC hdc, RECT rc, COLORREF core, COLORREF bg, int rings) {
    HGDIOBJ oldBr = SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
    for (int i = rings; i >= 1; i--) {
        COLORREF c = LerpColor(core, bg, (double)i / (rings + 1));
        HPEN p = CreatePen(PS_SOLID, 1, c);
        HGDIOBJ oldPen = SelectObject(hdc, p);
        RECT r2 = { rc.left - i, rc.top - i, rc.right + i, rc.bottom + i };
        int rad = 20 + i * 2;
        RoundRect(hdc, r2.left, r2.top, r2.right, r2.bottom, rad, rad);
        SelectObject(hdc, oldPen); DeleteObject(p);
    }
    SelectObject(hdc, oldBr);
}

static COLORREF PaintControlBackdrop(HWND child, HDC mdc, int w, int h);

LRESULT CALLBACK BrowseBtnProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    BtnState* st = (BtnState*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_CREATE:
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)new BtnState());
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        HDC mdc = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, w > 0 ? w : 1, h > 0 ? h : 1);
        HGDIOBJ ob = SelectObject(mdc, bmp);
        PaintControlBackdrop(hwnd, mdc, w, h);
        bool enabled = IsWindowEnabled(hwnd) != 0;
        COLORREF fill = !enabled ? RGB(18, 34, 22)
            : (st && st->pressed) ? RGB(0, 70, 30)
            : (st && st->hovered) ? CLR_BTN_PRIMARY_H : CLR_BTN_PRIMARY;
        PaintRoundedRect(mdc, rc, 6, fill, enabled ? CLR_ACCENT_DIM : CLR_BORDER, 1);
        SetBkMode(mdc, TRANSPARENT); SetTextColor(mdc, enabled ? CLR_TEXT_BRIGHT : CLR_TEXT_DIM);
        HFONT oF = (HFONT)SelectObject(mdc, hFontBold);
        wchar_t caption[128] = {}; GetWindowTextW(hwnd, caption, (int)_countof(caption));
        if (!caption[0]) wcscpy_s(caption, L"Browse\u2026");
        DrawText(mdc, caption, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mdc, oF);
        BitBlt(hdc, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, ob); DeleteObject(bmp); DeleteDC(mdc);
        EndPaint(hwnd, &ps); return 0;
    }
    case WM_MOUSEMOVE:
        if (IsWindowEnabled(hwnd) && st && !st->tracking) { TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 }; TrackMouseEvent(&t); st->tracking = true; }
        if (IsWindowEnabled(hwnd) && st && !st->hovered) { st->hovered = true; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    case WM_MOUSELEAVE:
        if (st) { st->hovered = false; st->tracking = false; st->pressed = false; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    case WM_ENABLE: InvalidateRect(hwnd, NULL, FALSE); return 0;
    case WM_LBUTTONDOWN: if (st && IsWindowEnabled(hwnd)) { st->pressed = true; SetCapture(hwnd); InvalidateRect(hwnd, NULL, FALSE); } return 0;
    case WM_LBUTTONUP: {
        if (st) {
            st->pressed = false;
            ReleaseCapture();
            POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
            RECT rc; GetClientRect(hwnd, &rc);
            if (PtInRect(&rc, pt)) { if (GetDlgCtrlID(hwnd) == IDC_BTN_PROJECT) OnBrowseProject(); else OnBrowse(); }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_DESTROY: delete st; SetWindowLongPtr(hwnd, GWLP_USERDATA, 0); return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK ActionBtnProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    BtnState* st = (BtnState*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_CREATE:
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)new BtnState());
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        HDC mdc = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, w > 0 ? w : 1, h > 0 ? h : 1);
        HGDIOBJ ob = SelectObject(mdc, bmp);
        PaintControlBackdrop(hwnd, mdc, w, h);
        bool en = IsWindowEnabled(hwnd) != 0;
        COLORREF fill = !en ? RGB(30, 40, 30)
            : (st && st->pressed) ? RGB(0, 120, 50)
            : (st && st->hovered) ? CLR_BTN_ACTION_H : CLR_BTN_ACTION;
        PaintRoundedRect(mdc, rc, 8, fill, en ? CLR_ACCENT : RGB(50, 70, 50), 2);
        SetBkMode(mdc, TRANSPARENT); SetTextColor(mdc, en ? RGB(0, 0, 0) : RGB(80, 100, 80));
        HFONT oF = (HFONT)SelectObject(mdc, hFontBold);
        DrawText(mdc, L"Obfuscate  \u2192", -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mdc, oF);
        BitBlt(hdc, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, ob); DeleteObject(bmp); DeleteDC(mdc);
        EndPaint(hwnd, &ps); return 0;
    }
    case WM_MOUSEMOVE:
        if (st && !st->tracking) { TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 }; TrackMouseEvent(&t); st->tracking = true; }
        if (st && !st->hovered) { st->hovered = true; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    case WM_MOUSELEAVE:
        if (st) { st->hovered = false; st->tracking = false; st->pressed = false; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    case WM_LBUTTONDOWN: if (st && IsWindowEnabled(hwnd)) { st->pressed = true; SetCapture(hwnd); InvalidateRect(hwnd, NULL, FALSE); } return 0;
    case WM_LBUTTONUP: {
        if (st && IsWindowEnabled(hwnd)) {
            st->pressed = false;
            ReleaseCapture();
            POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
            RECT rc; GetClientRect(hwnd, &rc);
            if (PtInRect(&rc, pt)) OnObfuscate();
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_ENABLE: InvalidateRect(hwnd, NULL, FALSE); return 0;
    case WM_DESTROY: delete st; SetWindowLongPtr(hwnd, GWLP_USERDATA, 0); return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK SegBtnProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    BtnState* st = (BtnState*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_CREATE:
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)new BtnState());
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        HDC mdc = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, w > 0 ? w : 1, h > 0 ? h : 1);
        HGDIOBJ ob = SelectObject(mdc, bmp);
        PaintControlBackdrop(hwnd, mdc, w, h);
        bool active = (g_symbolMode == (GetDlgCtrlID(hwnd) == IDC_BTN_EMBEDDED ? SymbolMode::Embedded : SymbolMode::Generate));
        COLORREF fill = active ? CLR_SEG_ON : (st && st->hovered ? RGB(40, 55, 40) : CLR_SEG_OFF);
        PaintRoundedRect(mdc, rc, 5, fill, active ? CLR_ACCENT : CLR_BORDER, 1);
        SetBkMode(mdc, TRANSPARENT); SetTextColor(mdc, active ? RGB(0, 0, 0) : CLR_TEXT);
        HFONT oF = (HFONT)SelectObject(mdc, hFontBold);
        wchar_t buf[128]; GetWindowText(hwnd, buf, 128);
        DrawText(mdc, buf, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mdc, oF);
        BitBlt(hdc, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, ob); DeleteObject(bmp); DeleteDC(mdc);
        EndPaint(hwnd, &ps); return 0;
    }
    case WM_MOUSEMOVE:
        if (st && !st->tracking) { TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 }; TrackMouseEvent(&t); st->tracking = true; }
        if (st && !st->hovered) { st->hovered = true; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    case WM_MOUSELEAVE:
        if (st) { st->hovered = false; st->tracking = false; InvalidateRect(hwnd, NULL, FALSE); }
        return 0;
    case WM_LBUTTONUP: {
        POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
        RECT rc; GetClientRect(hwnd, &rc);
        if (PtInRect(&rc, pt)) {
            SendMessage(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(hwnd), BN_CLICKED), (LPARAM)hwnd);
        }
        return 0;
    }
    case WM_DESTROY: delete st; SetWindowLongPtr(hwnd, GWLP_USERDATA, 0); return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void RegisterCustomButtonClasses(HINSTANCE hInst) {
    WNDCLASS wc = {};
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_HAND);
    wc.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    wc.lpfnWndProc = BrowseBtnProc; wc.lpszClassName = BTN_BROWSE_CLASS; RegisterClass(&wc);
    wc.lpfnWndProc = ActionBtnProc; wc.lpszClassName = BTN_ACTION_CLASS; RegisterClass(&wc);
    wc.lpfnWndProc = SegBtnProc;    wc.lpszClassName = BTN_SEG_CLASS;    RegisterClass(&wc);
}

// ============================================================================
// CARD / SECTION PAINTING
// ============================================================================
static void PaintCard(HDC hdc, RECT rc, const wchar_t* sectionTitle) {
    PaintRoundedGradientRect(hdc, rc, 10, CLR_CARD_TOP, CLR_CARD_BOTTOM, CLR_ACCENT, 1);
    if (sectionTitle && *sectionTitle) {
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, CLR_ACCENT);
        HFONT oF = (HFONT)SelectObject(hdc, hFontSection);
        TextOut(hdc, rc.left + 16, rc.top + 12, sectionTitle, (int)wcslen(sectionTitle));
        SelectObject(hdc, oF);
        HPEN p = CreatePen(PS_SOLID, 1, CLR_BORDER);
        HGDIOBJ op = SelectObject(hdc, p);
        MoveToEx(hdc, rc.left + 16, rc.top + 34, nullptr);
        LineTo(hdc, rc.right - 16, rc.top + 34);
        SelectObject(hdc, op); DeleteObject(p);
    }
}

static void DrawGreenFrame(HWND hwnd, bool windowDC) {
    RECT rc; GetWindowRect(hwnd, &rc); OffsetRect(&rc, -rc.left, -rc.top);
    HDC dc = windowDC ? GetWindowDC(hwnd) : GetDC(hwnd);
    if (!dc) return;
    if (!windowDC) GetClientRect(hwnd, &rc);
    HBRUSH br = CreateSolidBrush(CLR_ACCENT_DIM);
    FrameRect(dc, &rc, br);
    InflateRect(&rc, -1, -1);
    FrameRect(dc, &rc, br);
    DeleteObject(br);
    ReleaseDC(hwnd, dc);
}

static LRESULT CALLBACK GreenFrameSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
    UINT_PTR, DWORD_PTR isCombo) {
    switch (msg) {
    case WM_NCDESTROY: RemoveWindowSubclass(hwnd, GreenFrameSubclassProc, 2); break;
    case WM_NCPAINT: {
        LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        DrawGreenFrame(hwnd, true);
        return r;
    }
    case WM_PAINT: {
        LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        if (isCombo) DrawGreenFrame(hwnd, false);
        return r;
    }
    case WM_SETFOCUS: case WM_KILLFOCUS: case WM_ENABLE: {
        LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        RedrawWindow(hwnd, NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
        return r;
    }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK ComboSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
    UINT_PTR, DWORD_PTR) {
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_NCDESTROY: RemoveWindowSubclass(hwnd, ComboSubclassProc, 3); break;
    case WM_PAINT:
    case WM_PRINTCLIENT: {
        PAINTSTRUCT ps; HDC out = (msg == WM_PAINT) ? BeginPaint(hwnd, &ps) : (HDC)wParam;
        RECT rc; GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        HDC mdc = CreateCompatibleDC(out);
        HBITMAP bmp = CreateCompatibleBitmap(out, w, h);
        HGDIOBJ ob = SelectObject(mdc, bmp);

        HBRUSH bg = CreateSolidBrush(CLR_CTRL_BG); FillRect(mdc, &rc, bg); DeleteObject(bg);

        bool dropped = SendMessage(hwnd, CB_GETDROPPEDSTATE, 0, 0) != 0;
        RECT btn = { w - 24, 2, w - 2, h - 2 };
        HBRUSH bb = CreateSolidBrush(dropped ? CLR_ACCENT_DIM : RGB(0, 70, 25));
        FillRect(mdc, &btn, bb); DeleteObject(bb);

        int cx = (btn.left + btn.right) / 2, cy = (btn.top + btn.bottom) / 2;
        POINT tri[3] = { { cx - 5, cy - 2 }, { cx + 5, cy - 2 }, { cx, cy + 3 } };
        HBRUSH ab = CreateSolidBrush(CLR_ACCENT); HPEN ap = CreatePen(PS_SOLID, 1, CLR_ACCENT);
        HGDIOBJ oB = SelectObject(mdc, ab), oP = SelectObject(mdc, ap);
        Polygon(mdc, tri, 3);
        SelectObject(mdc, oB); SelectObject(mdc, oP); DeleteObject(ab); DeleteObject(ap);

        wchar_t txt[256] = {};
        int sel = (int)SendMessage(hwnd, CB_GETCURSEL, 0, 0);
        if (sel >= 0) SendMessage(hwnd, CB_GETLBTEXT, sel, (LPARAM)txt);
        HFONT f = (HFONT)SendMessage(hwnd, WM_GETFONT, 0, 0);
        HGDIOBJ oF = SelectObject(mdc, f ? f : GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(mdc, TRANSPARENT); SetTextColor(mdc, CLR_TEXT_BRIGHT);
        RECT tr = { 8, 0, btn.left - 4, h };
        DrawText(mdc, txt, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(mdc, oF);

        HBRUSH fb = CreateSolidBrush(CLR_ACCENT_DIM);
        RECT fr = rc; FrameRect(mdc, &fr, fb); InflateRect(&fr, -1, -1); FrameRect(mdc, &fr, fb);
        DeleteObject(fb);

        BitBlt(out, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, ob); DeleteObject(bmp); DeleteDC(mdc);
        if (msg == WM_PAINT) EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_KEYDOWN: case WM_KEYUP:
    case WM_SETFOCUS: case WM_KILLFOCUS: case WM_ENABLE: case CB_SETCURSEL: case CB_SHOWDROPDOWN: {
        LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
        return r;
    }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void PaintCheckboxStyle(HDC hdc, HWND hChk) {
    (void)hdc; (void)hChk;
}

static LRESULT CALLBACK CheckSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
    UINT_PTR, DWORD_PTR) {
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_NCDESTROY: RemoveWindowSubclass(hwnd, CheckSubclassProc, 1); break;
    case WM_PAINT:
    case WM_PRINTCLIENT: {
        PAINTSTRUCT ps; HDC hdcOut = (msg == WM_PAINT) ? BeginPaint(hwnd, &ps) : (HDC)wParam;
        RECT rc; GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        HDC mdc = CreateCompatibleDC(hdcOut);
        HBITMAP bmp = CreateCompatibleBitmap(hdcOut, w, h);
        HGDIOBJ oldBmp = SelectObject(mdc, bmp);

        COLORREF bgc = PaintControlBackdrop(hwnd, mdc, w, h);

        bool en = IsWindowEnabled(hwnd) != FALSE;
        bool checked = SendMessage(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
        COLORREF ink = en ? CLR_TEXT : RGB(70, 170, 95);
        COLORREF edge = en ? CLR_ACCENT : RGB(40, 110, 60);

        const int bs = 12; int by = (h - bs) / 2;
        RECT box = { 1, by, 1 + bs, by + bs };
        PaintRoundedRect(mdc, box, 3, bgc, edge, 1);
        if (checked) {
            HPEN pen = CreatePen(PS_SOLID, 2, en ? CLR_ACCENT : RGB(70, 170, 95));
            HGDIOBJ op = SelectObject(mdc, pen);
            MoveToEx(mdc, box.left + 3, by + 7, nullptr);
            LineTo(mdc, box.left + 6, by + 10);
            LineTo(mdc, box.left + 11, by + 4);
            SelectObject(mdc, op); DeleteObject(pen);
        }

        wchar_t txt[256] = {}; GetWindowText(hwnd, txt, 256);
        HFONT f = (HFONT)SendMessage(hwnd, WM_GETFONT, 0, 0);
        HGDIOBJ oldF = SelectObject(mdc, f ? f : GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(mdc, TRANSPARENT); SetTextColor(mdc, ink);
        RECT tr = { bs + 9, 0, w, h };
        DrawText(mdc, txt, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(mdc, oldF);

        BitBlt(hdcOut, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, oldBmp); DeleteObject(bmp); DeleteDC(mdc);
        if (msg == WM_PAINT) EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK: case WM_KEYDOWN: case WM_KEYUP:
    case WM_SETFOCUS: case WM_KILLFOCUS: case WM_ENABLE: case WM_SETTEXT: case BM_SETCHECK: case BM_CLICK: {
        LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
        return r;
    }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// ============================================================================
// MAIN WINDOW
// ============================================================================
static const int kCardSourceH = 170;
static const int kCardStyleH = 220;
static const int kCardEncH = 124;
static const int kCardOptH = 328;
static const int kCardSymH = 96;
static const int kCardActH = 104;
static const int kCardGap = 12;

static COLORREF PaintControlBackdrop(HWND child, HDC mdc, int w, int h) {
    HWND parent = GetParent(child);
    RECT rc; GetWindowRect(child, &rc);
    MapWindowPoints(HWND_DESKTOP, parent, (LPPOINT)&rc, 2);
    int cx = (rc.left + rc.right) / 2;
    int cy = (rc.top + rc.bottom) / 2;

    int cardTop = -1, cardBottom = -1;

    int lx1 = ColAX(), lx2 = lx1 + ColAW();
    int rx1 = RightX(), rx2 = rx1 + RightW();
    if (cx >= lx1 && cx < lx2) {
        const int t0 = 76;
        const int tops[4] = {
            t0,
            t0 + kCardSourceH + kCardGap,
            t0 + kCardSourceH + kCardGap + kCardStyleH + kCardGap,
            g_optCardTop
        };
        const int hs[4] = { kCardSourceH, kCardStyleH, kCardEncH, g_optCardH };
        for (int i = 0; i < 4; i++) {
            if (cy >= tops[i] && cy < tops[i] + hs[i]) {
                cardTop = tops[i]; cardBottom = tops[i] + hs[i];
                break;
            }
        }
    }
    else if (cx >= rx1 && cx < rx2) {
        const int t0 = 76;
        if (cy >= t0 && cy < t0 + kCardSymH) {
            cardTop = t0; cardBottom = t0 + kCardSymH;
        }
        else if (cy >= g_actionCardTop && cy < g_actionCardTop + kCardActH) {
            cardTop = g_actionCardTop; cardBottom = g_actionCardTop + kCardActH;
        }
        else if (cy >= g_logCardTop && cy < g_logCardBottom) {
            cardTop = g_logCardTop; cardBottom = g_logCardBottom;
        }
    }

    COLORREF c = CLR_CTRL_BG;
    if (cardTop >= 0 && cardBottom > cardTop) {
        double t = (double)(cy - cardTop) / (double)(cardBottom - cardTop);
        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;
        c = LerpColor(CLR_CARD_TOP, CLR_CARD_BOTTOM, t);
    }

    HBRUSH br = CreateSolidBrush(c);
    RECT fill = { 0, 0, w, h };
    FillRect(mdc, &fill, br);
    DeleteObject(br);
    return c;
}

static LRESULT CALLBACK CardLabelSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
    UINT_PTR, DWORD_PTR dimText) {
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_NCDESTROY: RemoveWindowSubclass(hwnd, CardLabelSubclassProc, 4); break;
    case WM_PAINT:
    case WM_PRINTCLIENT: {
        PAINTSTRUCT ps; HDC out = (msg == WM_PAINT) ? BeginPaint(hwnd, &ps) : (HDC)wParam;
        RECT rc; GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        HDC mdc = CreateCompatibleDC(out);
        HBITMAP bmp = CreateCompatibleBitmap(out, w > 0 ? w : 1, h > 0 ? h : 1);
        HGDIOBJ ob = SelectObject(mdc, bmp);
        PaintControlBackdrop(hwnd, mdc, w, h);
        wchar_t txt[256] = {};
        GetWindowTextW(hwnd, txt, 256);
        HFONT f = (HFONT)SendMessage(hwnd, WM_GETFONT, 0, 0);
        HGDIOBJ of = SelectObject(mdc, f ? f : GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(mdc, TRANSPARENT);
        SetTextColor(mdc, dimText ? CLR_TEXT_DIM : CLR_TEXT);
        DrawTextW(mdc, txt, -1, &rc, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(mdc, of);
        BitBlt(out, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, ob); DeleteObject(bmp); DeleteDC(mdc);
        if (msg == WM_PAINT) EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SETTEXT: {
        LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
        InvalidateRect(hwnd, NULL, FALSE);
        return r;
    }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void LayoutControls(HWND hwnd) {
    RECT cr; GetClientRect(hwnd, &cr);
    g_clientW = cr.right; g_clientH = cr.bottom;

    int axc = ColAX(), awc = ColAW();
    int ax = axc + CardInner();
    int aw = awc - CardInner() * 2;
    int ay = 76;

    MoveWindow(hComboLang, ax, ay + 32, aw, 150, TRUE);
    MoveWindow(hEditPath, ax, ay + 92, aw, 24, TRUE);
    MoveWindow(hBtnBrowse, ax, ay + 128, 90, 22, TRUE);
    MoveWindow(hBtnProject, ax + 100, ay + 128, 132, 22, TRUE);
    ay += kCardSourceH + kCardGap;

    {
        int rowH3 = 24, colGap = 8;
        int thirdW = (aw - colGap * 2) / 3;
        int sy = ay + 20;
        MoveWindow(hChkO0o, ax, sy, thirdW, rowH3, TRUE);
        MoveWindow(hChkVWV, ax + thirdW + colGap, sy, thirdW, rowH3, TRUE);
        MoveWindow(hChkI1L, ax + (thirdW + colGap) * 2, sy, thirdW, rowH3, TRUE);
        sy += rowH3 + 24;
        MoveWindow(hLblAdvanced2, ax, sy, aw, 14, TRUE);
        sy += 14 + 26;
        MoveWindow(hChkDeadCode, ax, sy, aw, rowH3, TRUE);
        sy += rowH3 + 16;
        MoveWindow(hChkMix, ax, sy, aw, rowH3, TRUE);
        sy += rowH3 + 16;
        MoveWindow(hCmbCount, ax, sy, 160, 20, TRUE);
    }
    ay += kCardStyleH + kCardGap;

    {
        int rowH3 = 18, colGap = 8;
        int halfW = (aw - colGap) / 2;
        int sy = ay + 16;
        MoveWindow(hChkStrEnc, ax, sy, halfW, rowH3, TRUE);
        MoveWindow(hChkInjectDecrypt, ax + halfW + colGap, sy, halfW, rowH3, TRUE);
        sy += rowH3 + 14;
        MoveWindow(hChkSkipEncrypted, ax, sy, halfW, rowH3, TRUE);
        MoveWindow(hChkStrExcl, ax + halfW + colGap, sy, halfW, rowH3, TRUE);
        sy += rowH3 + 16;
        MoveWindow(hEditStrExcl, ax, sy, aw, 20, TRUE);
    }
    ay += kCardEncH + kCardGap;

    g_optCardTop = ay;
    g_optCardH = g_clientH - 24 - g_optCardTop;
    if (g_optCardH < kCardOptH) g_optCardH = kCardOptH;
    {
        int rowH = (g_optCardH - 44) / 12;
        if (rowH < 20) rowH = 20;
        if (rowH > 32) rowH = 32;
        int row = g_optCardTop + 16;
        HWND optChks[] = {
            hChkClasses, hChkControls, hChkPublic, hChkCustom, hChkSkipExternal,
            hChkMacros, hChkLabels, hChkOperators, hChkNamespaces,
            hChkTypedefs, hChkTemplates, hChkPrecomp
        };
        for (int i = 0; i < 12; i++) MoveWindow(optChks[i], ax, row + rowH * i, aw, 20, TRUE);
        MoveWindow(hEditCustom, ax, row + rowH * 12, aw, 22, TRUE);
    }
    ay += g_optCardH;

    g_stackHCache = ay - 92;

    int bxc = RightX(), bwc = RightW();
    int bx = bxc + CardInner();
    int bw = bwc - CardInner() * 2;
    int by = 76;

    MoveWindow(hSegEmbedded, bx, by + 36, bw / 2 - 8, 26, TRUE);
    MoveWindow(hSegGenerate, bx + bw / 2 + 8, by + 36, bw / 2 - 8, 26, TRUE);
    MoveWindow(hBtnRefresh, bx, by + 66, bw, 24, TRUE);
    by += kCardSymH + kCardGap;

    MoveWindow(hBtnObfuscate, bx, by + 36, bw, 30, TRUE);
    MoveWindow(hProgress, bx, by + 72, bw, 6, TRUE);
    MoveWindow(hStatus, bx, by + 82, bw, 16, TRUE);
    g_actionCardTop = by;
    by += kCardActH + kCardGap;

    int rxc = RightX(), rwc = RightW();
    g_logCardTop = by;
    int logTop = g_logCardTop + 34;
    int logBottom = g_optCardTop + g_optCardH;
    g_logCardBottom = logBottom;
    g_cardLogHCache = logBottom - g_logCardTop;

    int fullLogH = logBottom - logTop - 1;
    double t = g_logAnimT; if (t < 0.0) t = 0.0; if (t > 1.0) t = 1.0;
    int btnReserve = kShowLogBtnH + 8;
    int curLogH = fullLogH - (int)(btnReserve * t + 0.5);
    if (curLogH < 20) curLogH = 20;
    int curTop = logTop;
    int showLogY = logBottom - kShowLogBtnH - 8;

    MoveWindow(hLog, rxc + 1, curTop, rwc - 2, curLogH, TRUE);

    int logLen = GetWindowTextLength(hLog);
    SendMessage(hLog, EM_SETSEL, logLen, logLen);
    SendMessage(hLog, EM_SCROLLCARET, 0, 0);

    MoveWindow(hBtnShowLog, rxc + 1, showLogY, rwc - 2, kShowLogBtnH, TRUE);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        InitFonts();

        hTitleStatic = NULL;
        hVersion = NULL;

        SetTimer(hwnd, 1, 60, NULL);
        g_animStart = GetTickCount64();

        hComboLang = CreateWindow(L"COMBOBOX", L"", WS_VISIBLE | WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL, 0, 0, 100, 150, hwnd, (HMENU)IDC_LANG_COMBO, GetModuleHandle(NULL), NULL);
        SetWindowSubclass(hComboLang, ComboSubclassProc, 3, 0);
        SendMessage(hComboLang, CB_SETITEMHEIGHT, (WPARAM)-1, 20);
        SendMessage(hComboLang, CB_SETITEMHEIGHT, 0, 20);
        SetWindowTheme(hComboLang, L"", L"");
        SendMessage(hComboLang, WM_SETFONT, (WPARAM)hFontUI, TRUE);
        SendMessage(hComboLang, CB_ADDSTRING, 0, (LPARAM)L"VB.NET (.vb)");
        SendMessage(hComboLang, CB_ADDSTRING, 0, (LPARAM)L"C# (.cs)");
        SendMessage(hComboLang, CB_ADDSTRING, 0, (LPARAM)L"C++ (.cpp/.h)");
        SendMessage(hComboLang, CB_SETCURSEL, 2, 0);

        hEditPath = CreateWindowEx(0, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_READONLY | ES_AUTOHSCROLL, 0, 0, 100, 24, hwnd, (HMENU)IDC_FILEPATH, GetModuleHandle(NULL), NULL);
        SendMessage(hEditPath, WM_SETFONT, (WPARAM)hFontTiny, TRUE);
        SendMessage(hEditPath, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(6, 6));

        hBtnBrowse = CreateWindow(BTN_BROWSE_CLASS, L"", WS_VISIBLE | WS_CHILD | WS_TABSTOP, 0, 0, 90, 24, hwnd, (HMENU)IDC_BROWSE, GetModuleHandle(NULL), NULL);
        hBtnProject = CreateWindow(BTN_BROWSE_CLASS, L"Open Project...", WS_VISIBLE | WS_CHILD | WS_TABSTOP, 0, 0, 132, 24, hwnd, (HMENU)IDC_BTN_PROJECT, GetModuleHandle(NULL), NULL);

        auto mkCheck = [&](const wchar_t* text, int id, bool checked) {
            HWND h = CreateWindow(L"BUTTON", text, WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX, 0, 0, 100, 22, hwnd, (HMENU)(INT_PTR)id, GetModuleHandle(NULL), NULL);
            SendMessage(h, WM_SETFONT, (WPARAM)hFontUI, TRUE);
            SetWindowTheme(h, L"", L"");
            SetWindowSubclass(h, CheckSubclassProc, 1, 0);
            if (checked) SendMessage(h, BM_SETCHECK, BST_CHECKED, 0);
            return h;
            };

        hChkClasses = mkCheck(L"Exclude class names", IDC_CHK_CLASSES, true);
        hChkControls = mkCheck(L"Exclude control names", IDC_CHK_CONTROLS, false);
        hChkPublic = mkCheck(L"Skip public declarations", IDC_CHK_PUBLIC, true);
        hChkCustom = mkCheck(L"Exclude custom names", IDC_CHK_CUSTOM, false);

        hEditCustom = CreateWindowEx(0, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL, 0, 0, 100, 22, hwnd, (HMENU)IDC_CUSTOM_NAMES, GetModuleHandle(NULL), NULL);
        SendMessage(hEditCustom, WM_SETFONT, (WPARAM)hFontMonoSmall, TRUE);
        SendMessage(hEditCustom, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(6, 6));
        EnableWindow(hEditCustom, FALSE);

        hChkMacros = mkCheck(L"Preserve macros", IDC_CHK_MACROS, true);
        hChkLabels = mkCheck(L"Preserve labels", IDC_CHK_LABELS, true);
        hChkOperators = mkCheck(L"Preserve operators", IDC_CHK_OPERATORS, true);
        hChkNamespaces = mkCheck(L"Preserve namespaces", IDC_CHK_NAMESPACES, true);
        hChkTypedefs = mkCheck(L"Preserve typedefs", IDC_CHK_TYPEDEFS, true);
        hChkTemplates = mkCheck(L"Preserve templates", IDC_CHK_TEMPLATES, true);
        hChkPrecomp = mkCheck(L"Skip preprocessor #if 0 blocks", IDC_CHK_PRECOMP, true);
        for (HWND h : { hChkMacros, hChkLabels, hChkOperators, hChkNamespaces, hChkTypedefs, hChkTemplates, hChkPrecomp })
            EnableWindow(h, TRUE);

        EnableWindow(hChkControls, FALSE);
        EnableWindow(hChkPublic, TRUE);

        hChkO0o = mkCheck(L"O0o", IDC_CHK_O0O, true);
        hChkVWV = mkCheck(L"vWw", IDC_CHK_VWV, false);
        hChkI1L = mkCheck(L"I1lL", IDC_CHK_I1L, false);

        hLblAdvanced2 = CreateWindow(L"STATIC", L"[ Protection ]", WS_VISIBLE | WS_CHILD | SS_LEFT, 0, 0, 260, 18, hwnd, NULL, GetModuleHandle(NULL), NULL);
        SendMessage(hLblAdvanced2, WM_SETFONT, (WPARAM)hFontSection, TRUE);
        SetWindowSubclass(hLblAdvanced2, CardLabelSubclassProc, 4, 0);

        hChkDeadCode = mkCheck(L"Dead code injection", IDC_CHK_DEADCODE, false);
        hChkMix = mkCheck(L"Interleave code", IDC_CHK_MIX, false);

        hCmbCount = CreateWindow(L"COMBOBOX", L"", WS_VISIBLE | WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL, 0, 0, 100, 72, hwnd, (HMENU)IDC_CMB_COUNT, GetModuleHandle(NULL), NULL);
        SetWindowSubclass(hCmbCount, ComboSubclassProc, 3, 0);
        SendMessage(hCmbCount, CB_SETITEMHEIGHT, (WPARAM)-1, 16);
        SetWindowTheme(hCmbCount, L"", L"");
        SendMessage(hCmbCount, WM_SETFONT, (WPARAM)hFontUI, TRUE);
        for (const wchar_t* s : { L"3 junk members", L"6 junk members", L"9 junk members", L"12 junk members" })
            SendMessage(hCmbCount, CB_ADDSTRING, 0, (LPARAM)s);
        SendMessage(hCmbCount, CB_SETCURSEL, 1, 0);

        hChkStrEnc = mkCheck(L"String encryption", IDC_CHK_STRENC, false);
        hChkInjectDecrypt = mkCheck(L"Inject decrypt module", IDC_CHK_INJECT_DECRYPT, false);
        hChkSkipEncrypted = mkCheck(L"Skip already-encrypted strings", IDC_CHK_SKIP_ENCRYPTED, true);
        hChkSkipExternal = mkCheck(L"Skip external members", IDC_CHK_SKIP_EXTERNAL, false);
        hChkStrExcl = mkCheck(L"Custom string exclusion list", IDC_CHK_STREXCL, false);

        hEditStrExcl = CreateWindowEx(0, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL, 0, 0, 100, 22, hwnd, (HMENU)IDC_EDIT_STREXCL, GetModuleHandle(NULL), NULL);
        SendMessage(hEditStrExcl, WM_SETFONT, (WPARAM)hFontMonoSmall, TRUE);
        SendMessage(hEditStrExcl, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(6, 6));
        EnableWindow(hEditStrExcl, FALSE);

        for (HWND h : { hChkDeadCode, hChkMix, hCmbCount, hChkStrEnc, hChkInjectDecrypt, hChkSkipEncrypted, hChkSkipExternal, hChkStrExcl, hEditStrExcl })
            EnableWindow(h, FALSE);

        hSegEmbedded = CreateWindow(BTN_SEG_CLASS, L"Embedded", WS_VISIBLE | WS_CHILD | WS_TABSTOP, 0, 0, 100, 34, hwnd, (HMENU)IDC_BTN_EMBEDDED, GetModuleHandle(NULL), NULL);
        hSegGenerate = CreateWindow(BTN_SEG_CLASS, L"Generate", WS_VISIBLE | WS_CHILD | WS_TABSTOP, 0, 0, 100, 34, hwnd, (HMENU)IDC_BTN_GENERATE, GetModuleHandle(NULL), NULL);
        hBtnRefresh = CreateWindow(L"BUTTON", L"Refresh / Regenerate symbols", WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 100, 24, hwnd, (HMENU)IDC_BTN_REFRESH, GetModuleHandle(NULL), NULL);
        SendMessage(hBtnRefresh, WM_SETFONT, (WPARAM)hFontUI, TRUE);

        hBtnObfuscate = CreateWindow(BTN_ACTION_CLASS, L"", WS_VISIBLE | WS_CHILD | WS_TABSTOP | WS_DISABLED, 0, 0, 100, 30, hwnd, (HMENU)IDC_OBFUSCATE, GetModuleHandle(NULL), NULL);

        hProgress = CreateWindow(PROGRESS_CLASS, L"", WS_VISIBLE | WS_CHILD | PBS_SMOOTH, 0, 0, 100, 8, hwnd, (HMENU)IDC_PROGRESS, GetModuleHandle(NULL), NULL);
        SendMessage(hProgress, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
        SendMessage(hProgress, PBM_SETPOS, 0, 0);
        SendMessage(hProgress, PBM_SETBKCOLOR, 0, (LPARAM)RGB(20, 30, 20));
        SendMessage(hProgress, PBM_SETBARCOLOR, 0, (LPARAM)CLR_ACCENT);
        ShowWindow(hProgress, SW_HIDE);

        hStatus = CreateWindow(L"STATIC", L"Ready", WS_VISIBLE | WS_CHILD | SS_LEFT, 0, 0, 100, 20, hwnd, (HMENU)IDC_STATUS, GetModuleHandle(NULL), NULL);
        SetWindowSubclass(hStatus, CardLabelSubclassProc, 4, 1);
        SendMessage(hStatus, WM_SETFONT, (WPARAM)hFontSmall, TRUE);

        LoadLibrary(L"Msftedit.dll");
        hLog = CreateWindowEx(0, MSFTEDIT_CLASS, L"", WS_VISIBLE | WS_CHILD | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 0, 0, 100, 100, hwnd, (HMENU)IDC_LOG, GetModuleHandle(NULL), NULL);
        SendMessage(hLog, WM_SETFONT, (WPARAM)hFontMono, TRUE);
        SendMessage(hLog, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(6, 6));
        SendMessage(hLog, EM_SETBKGNDCOLOR, 0, (LPARAM)CLR_LOG_BG);

        hBtnShowLog = CreateWindow(L"BUTTON", L"Show Log", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 100, kShowLogBtnH, hwnd, (HMENU)IDC_BTN_SHOWLOG, GetModuleHandle(NULL), NULL);

        LogMessage(L"// Obfuscator v3.1 ready", CLR_ACCENT);
        LogMessage(L"// symbol source: .\\elements\\", CLR_TEXT_DIM);
        LogSymbolCounts(L"// loaded");
        {
            for (HWND h : { hChkDeadCode, hChkMix, hCmbCount, hChkStrEnc })
                EnableWindow(h, TRUE);
            EnableWindow(hChkSkipExternal, GetSelectedLang() == Lang::VB);
            UpdateStringEncryptionDependents();
        }
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hCtrl = (HWND)lParam;
        wchar_t cls[16] = {};
        GetClassNameW(hCtrl, cls, 16);
        if (_wcsicmp(cls, L"Edit") == 0) {
            SetBkMode(hdc, OPAQUE);
            SetBkColor(hdc, CLR_EDIT_BG_OFF);
            SetTextColor(hdc, CLR_TEXT_DIM);
            static HBRUSH s_brOff = CreateSolidBrush(CLR_EDIT_BG_OFF);
            return (LRESULT)s_brOff;
        }
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, (hCtrl == hStatus) ? CLR_TEXT_DIM : CLR_TEXT);
        return (LRESULT)GetStockObject(HOLLOW_BRUSH);
    }
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetBkMode(hdc, OPAQUE);
        SetBkColor(hdc, CLR_EDIT_BG);
        SetTextColor(hdc, CLR_TEXT_BRIGHT);
        static HBRUSH s_br = CreateSolidBrush(CLR_EDIT_BG);
        return (LRESULT)s_br;
    }
    case WM_CTLCOLORLISTBOX: {
        HDC hdc = (HDC)wParam;
        SetBkMode(hdc, TRANSPARENT);
        SetBkColor(hdc, CLR_EDIT_BG);
        SetTextColor(hdc, CLR_TEXT_BRIGHT);
        static HBRUSH s_br = CreateSolidBrush(CLR_EDIT_BG);
        return (LRESULT)s_br;
    }
    case WM_MEASUREITEM: {
        MEASUREITEMSTRUCT* mi = (MEASUREITEMSTRUCT*)lParam;
        if (mi && mi->CtlType == ODT_COMBOBOX) { mi->itemHeight = 20; return TRUE; }
        break;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* di = (DRAWITEMSTRUCT*)lParam;
        if (di && (di->CtlID == IDC_LANG_COMBO || di->CtlID == IDC_CMB_COUNT)) {
            if ((int)di->itemID < 0) return TRUE;
            bool hot = (di->itemState & ODS_SELECTED) != 0;
            HBRUSH br = CreateSolidBrush(hot ? CLR_ACCENT : CLR_CTRL_BG);
            FillRect(di->hDC, &di->rcItem, br); DeleteObject(br);
            wchar_t t[256] = {};
            SendMessage(di->hwndItem, CB_GETLBTEXT, di->itemID, (LPARAM)t);
            SetBkMode(di->hDC, TRANSPARENT);
            SetTextColor(di->hDC, hot ? RGB(0, 60, 20) : CLR_TEXT);
            HFONT oF = (HFONT)SelectObject(di->hDC, hFontUI);
            RECT tr = di->rcItem; tr.left += 8;
            DrawText(di->hDC, t, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(di->hDC, oF);
            return TRUE;
        }
        if (di && (di->CtlID == IDC_BTN_REFRESH || di->CtlID == IDC_BTN_SHOWLOG)) {
            RECT rc = di->rcItem;
            int w = rc.right - rc.left, h = rc.bottom - rc.top;
            HDC mdc = CreateCompatibleDC(di->hDC);
            HBITMAP bmp = CreateCompatibleBitmap(di->hDC, w, h);
            HGDIOBJ ob = SelectObject(mdc, bmp);
            HBRUSH cb = CreateSolidBrush(CLR_CARD_BOTTOM); RECT all = { 0, 0, w, h }; FillRect(mdc, &all, cb); DeleteObject(cb);
            bool pressed = (di->itemState & ODS_SELECTED) != 0;
            POINT pt; GetCursorPos(&pt); ScreenToClient(di->hwndItem, &pt);
            bool hot = PtInRect(&all, pt) != FALSE;
            COLORREF fill = pressed ? CLR_ACCENT : (hot ? RGB(0, 200, 65) : CLR_SEG_ON);
            PaintRoundedRect(mdc, all, 6, fill, CLR_ACCENT, 1);
            SetBkMode(mdc, TRANSPARENT); SetTextColor(mdc, RGB(0, 0, 0));
            HFONT oF = (HFONT)SelectObject(mdc, hFontBold);
            wchar_t buf[128]; GetWindowText(di->hwndItem, buf, 128);
            DrawText(mdc, buf, -1, &all, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(mdc, oF);
            BitBlt(di->hDC, rc.left, rc.top, w, h, mdc, 0, 0, SRCCOPY);
            SelectObject(mdc, ob); DeleteObject(bmp); DeleteDC(mdc);
            return TRUE;
        }
        break;
    }
    case WM_CTLCOLORBTN: {
        HDC hdc = (HDC)wParam;
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, CLR_TEXT);
        return (LRESULT)GetStockObject(NULL_BRUSH);
    }
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rc; GetClientRect(hwnd, &rc);
        HBRUSH br = CreateSolidBrush(CLR_BG);
        FillRect(hdc, &rc, br);
        DeleteObject(br);
        return TRUE;
    }

    case WM_NCCALCSIZE:
        if (wParam == TRUE) return 0;
        break;

    case WM_TIMER: {
        if (wParam == 1) {
            g_animTick++;
            if (g_logCollapsed && g_logAnimT < 1.0) {
                g_logAnimT += 0.22;
                if (g_logAnimT >= 1.0) { g_logAnimT = 1.0; ShowWindow(hBtnShowLog, SW_SHOW); }
                LayoutControls(hwnd);
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }

    case WM_LBUTTONDOWN: {
        int mx = GET_X_LPARAM(lParam), my = GET_Y_LPARAM(lParam);
        POINT pt = { mx, my };
        if (PtInRect(&g_btnCloseRect, pt)) { PostMessage(hwnd, WM_CLOSE, 0, 0); return 0; }
        if (PtInRect(&g_btnMinRect, pt)) { ShowWindow(hwnd, SW_MINIMIZE); return 0; }
        if (my < HEADER_H) {
            POINT scr; GetCursorPos(&scr);
            ReleaseCapture();
            SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(scr.x, scr.y));
            return 0;
        }
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdcScreen = BeginPaint(hwnd, &ps);
        RECT cr; GetClientRect(hwnd, &cr);
        HDC hdc = CreateCompatibleDC(hdcScreen);
        HBITMAP bmpBuf = CreateCompatibleBitmap(hdcScreen, cr.right > 0 ? cr.right : 1, cr.bottom > 0 ? cr.bottom : 1);
        HGDIOBJ oldBuf = SelectObject(hdc, bmpBuf);

        {
            TRIVERTEX vert[2] = {};
            vert[0].x = cr.left; vert[0].y = cr.top;
            vert[0].Red = (COLOR16)(GetRValue(CLR_BG) << 8); vert[0].Green = (COLOR16)(GetGValue(CLR_BG) << 8); vert[0].Blue = (COLOR16)(GetBValue(CLR_BG) << 8);
            vert[1].x = cr.right; vert[1].y = cr.bottom;
            vert[1].Red = (COLOR16)(GetRValue(CLR_BG_LO) << 8); vert[1].Green = (COLOR16)(GetGValue(CLR_BG_LO) << 8); vert[1].Blue = (COLOR16)(GetBValue(CLR_BG_LO) << 8);
            GRADIENT_RECT gr = { 0, 1 };
            GradientFill(hdc, vert, 2, &gr, 1, GRADIENT_FILL_RECT_V);
        }

        {
            const int cw = cr.right, ch = cr.bottom;
            if (cw > 0 && ch > 0) {
                ULONGLONG eff = (GetTickCount64() - g_animStart) / 16ull;
                bool wrapped = (eff < g_lastEff);
                bool clean = wrapped || !g_glitchEnabled;

                bool rolling = false;
                double boost = 1.0;
                if (!clean) {
                    rolling = (eff < g_rollUntil);
                    if (!rolling && eff >= g_rollNext) {
                        g_rollUntil = eff + 10;
                        std::uniform_int_distribution<unsigned long long> rollD(180, 300);
                        g_rollNext = eff + rollD(g_glitchRng);
                    }
                    boost = rolling ? 1.5 : 1.0;
                }

                {
                    int sweepY = (int)((eff + (rolling ? (unsigned long long)ch / 2 : 0ull))
                        % (unsigned long long)ch);
                    for (int d = -2; d <= 2; d++) {
                        int y = sweepY + d;
                        if (y < 0 || y >= ch) continue;
                        double fade = 1.0 - (std::abs(d) / 3.0);
                        if (fade <= 0.0) continue;
                        double k = fade * 0.35 * boost;
                        if (k > 1.0) k = 1.0;
                        HPEN pen = CreatePen(PS_SOLID, 1, LerpColor(CLR_BG, CLR_ACCENT, k));
                        HGDIOBJ op = SelectObject(hdc, pen);
                        MoveToEx(hdc, 0, y, nullptr);
                        LineTo(hdc, cw, y);
                        SelectObject(hdc, op);
                        DeleteObject(pen);
                    }
                }

                if (!clean) {
                    if (eff >= g_tearNext) {
                        std::uniform_int_distribution<int> cntD(1, 3), yD(0, ch - 1),
                            hD(2, 10), magD(8, 40), signD(0, 1), lifeD(4, 8), gapD(40, 90);
                        g_tearCount = cntD(g_glitchRng);
                        for (int i = 0; i < g_tearCount && i < 3; i++) {
                            int y = yD(g_glitchRng);
                            int h = hD(g_glitchRng);
                            if (y + h > ch) h = ch - y;
                            g_tears[i].y = y;
                            g_tears[i].h = h;
                            g_tears[i].dx = magD(g_glitchRng) * (signD(g_glitchRng) ? 1 : -1);
                        }
                        g_tearUntil = eff + (unsigned long long)lifeD(g_glitchRng);
                        g_tearNext = g_tearUntil + (unsigned long long)gapD(g_glitchRng);
                    }
                    if (eff < g_tearUntil) {
                        for (int i = 0; i < g_tearCount && i < 3; i++) {
                            BitBlt(hdc, g_tears[i].dx, g_tears[i].y, cw, g_tears[i].h,
                                hdc, 0, g_tears[i].y, SRCCOPY);
                        }
                    }

                    if (eff >= g_noiseNext) {
                        std::uniform_int_distribution<int> nD(30, 60), xD(0, cw - 1),
                            lenD(4, 24), yD(0, ch - 1);
                        std::uniform_real_distribution<double> kD(0.15, 0.55);
                        g_noiseCount = nD(g_glitchRng);
                        if (g_noiseCount > 60) g_noiseCount = 60;
                        for (int i = 0; i < g_noiseCount; i++) {
                            int x = xD(g_glitchRng);
                            int len = lenD(g_glitchRng);
                            if (x + len > cw) len = cw - x;
                            g_noiseSegs[i].x = x;
                            g_noiseSegs[i].len = len;
                            g_noiseSegs[i].y = yD(g_glitchRng);
                            g_noiseSegs[i].k = kD(g_glitchRng);
                        }
                        g_noiseNext = eff + 6;
                    }
                    for (int i = 0; i < g_noiseCount; i++) {
                        HPEN pen = CreatePen(PS_SOLID, 1, LerpColor(CLR_BG, CLR_ACCENT, g_noiseSegs[i].k));
                        HGDIOBJ op = SelectObject(hdc, pen);
                        MoveToEx(hdc, g_noiseSegs[i].x, g_noiseSegs[i].y, nullptr);
                        LineTo(hdc, g_noiseSegs[i].x + g_noiseSegs[i].len, g_noiseSegs[i].y);
                        SelectObject(hdc, op);
                        DeleteObject(pen);
                    }

                    if (eff % 20 < 3) {
                        if (eff % 40 == 0) {
                            std::uniform_int_distribution<int> gD(2, 4), sD(0, 1);
                            g_ghostDx = gD(g_glitchRng) * (sD(g_glitchRng) ? 1 : -1);
                        }
                        int gy = (int)(eff % (unsigned long long)ch);
                        HPEN pen = CreatePen(PS_SOLID, 1, LerpColor(CLR_BG, RGB(255, 40, 40), 0.15));
                        HGDIOBJ op = SelectObject(hdc, pen);
                        MoveToEx(hdc, g_ghostDx, gy, nullptr);
                        LineTo(hdc, cw + g_ghostDx, gy);
                        SelectObject(hdc, op);
                        DeleteObject(pen);
                    }
                }

                g_lastEff = eff;
            }
        }

        {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, CLR_TEXT);
            HGDIOBJ oF = SelectObject(hdc, hFontTitle);
            TextOutW(hdc, 24, 14, L"root@obfuscator:~#", 18);
            SelectObject(hdc, hFontSmall);
            const wchar_t* sub = L"// rename obfuscator :: vb.net / c# / c++";
            TextOutW(hdc, 24, 42, sub, (int)wcslen(sub));
            RECT rv = { cr.right - 24 - 160, 34, cr.right - 24, 50 };
            DrawTextW(hdc, L"v3.1", -1, &rv, DT_RIGHT | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(hdc, oF);
        }
        int axc = ColAX(), awc = ColAW();
        int ay = 76;
        int srcTop = ay;
        RECT rSrc = { axc, ay, axc + awc, ay + kCardSourceH };
        PaintCard(hdc, rSrc, L""); ay += kCardSourceH + kCardGap;

        RECT rStyle = { axc, ay, axc + awc, ay + kCardStyleH };
        PaintCard(hdc, rStyle, L""); ay += kCardStyleH + kCardGap;

        RECT rEnc = { axc, ay, axc + awc, ay + kCardEncH };
        PaintCard(hdc, rEnc, L""); ay += kCardEncH + kCardGap;

        RECT rOpt = { axc, g_optCardTop, axc + awc, g_optCardTop + g_optCardH };
        PaintCard(hdc, rOpt, L"");

        int bxc = RightX(), bwc = RightW();
        int by = 76;
        RECT rSym = { bxc, by, bxc + bwc, by + kCardSymH };
        PaintCard(hdc, rSym, L"SYMBOL SOURCE"); by += kCardSymH + kCardGap;

        RECT rAct = { bxc, g_actionCardTop, bxc + bwc, g_actionCardTop + kCardActH };
        {
            double phase = (sin(g_animTick * 0.05) + 1.0) * 0.5;
            COLORREF glowCore = LerpColor(CLR_ACCENT_DIM, CLR_ACCENT, phase);
            PaintGlowRing(hdc, rAct, glowCore, CLR_BG, 4);
        }
        PaintCard(hdc, rAct, L"ACTION");

        RECT rLog = { bxc, g_logCardTop, bxc + bwc, g_logCardTop + g_cardLogHCache };
        PaintCard(hdc, rLog, L"LOG");

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, CLR_TEXT);
        HFONT oF = (HFONT)SelectObject(hdc, hFontUI);
        TextOut(hdc, axc + CardInner(), srcTop + 10, L"Language", 8);
        TextOut(hdc, axc + CardInner(), srcTop + 74, L"File", 4);
        SelectObject(hdc, oF);

        {
            int bw = 26, bh = 20, gap = 6, top = 14;
            g_btnCloseRect = { g_clientW - 24 - bw, top, g_clientW - 24, top + bh };
            g_btnMinRect = { g_btnCloseRect.left - gap - bw, top, g_btnCloseRect.left - gap, top + bh };

            HFONT oF2 = (HFONT)SelectObject(hdc, hFontBold);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, CLR_TEXT_DIM);
            RECT rMin = g_btnMinRect, rClose = g_btnCloseRect;
            DrawText(hdc, L"_", 1, &rMin, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SetTextColor(hdc, CLR_ERROR);
            DrawText(hdc, L"X", 1, &rClose, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(hdc, oF2);
        }

        {
            RECT full = cr;
            full.right -= 1; full.bottom -= 1;
            HPEN p = CreatePen(PS_SOLID, 1, CLR_BORDER_HI);
            HGDIOBJ op = SelectObject(hdc, p);
            HGDIOBJ ob = SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
            RoundRect(hdc, full.left, full.top, full.right, full.bottom, 18, 18);
            SelectObject(hdc, op); SelectObject(hdc, ob); DeleteObject(p);
        }

        {
            HBRUSH fb = CreateSolidBrush(CLR_ACCENT_DIM);
            for (HWND hc : { hEditPath, hEditCustom, hEditStrExcl }) {
                RECT r; GetWindowRect(hc, &r);
                MapWindowPoints(NULL, hwnd, (LPPOINT)&r, 2);
                InflateRect(&r, 2, 2); FrameRect(hdc, &r, fb);
                InflateRect(&r, -1, -1); FrameRect(hdc, &r, fb);
            }
            DeleteObject(fb);
        }

        BitBlt(hdcScreen, 0, 0, cr.right, cr.bottom, hdc, 0, 0, SRCCOPY);
        SelectObject(hdc, oldBuf); DeleteObject(bmpBuf); DeleteDC(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_SIZE: {
        LayoutControls(hwnd);
        RECT wr; GetWindowRect(hwnd, &wr);
        HRGN rgn = CreateRoundRectRgn(0, 0, wr.right - wr.left + 1, wr.bottom - wr.top + 1, 18, 18);
        SetWindowRgn(hwnd, rgn, TRUE);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }

    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm = (MINMAXINFO*)lParam;
        mm->ptMinTrackSize.x = 640;
        mm->ptMinTrackSize.y = 960;
        return 0;
    }

    case WM_APPEND_LOG_MESSAGE: {
        AsyncLogPacket* packet = reinterpret_cast<AsyncLogPacket*>(lParam);
        if (packet) {
            AppendLogMessageOnUiThread(packet->message, packet->color);
            delete packet;
        }
        return 0;
    }

    case WM_OBFUSCATION_WORKER_DONE:
        g_obfuscationWorkerRunning = false;
        EnableWindow(hBtnObfuscate, TRUE); EnableWindow(hBtnBrowse, TRUE); if (hBtnProject) EnableWindow(hBtnProject, TRUE);
        ShowWindow(hProgress, SW_HIDE);
        SetWindowText(hStatus, L"ready");
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wParam), code = HIWORD(wParam);
        if (id == IDC_BROWSE && code == BN_CLICKED) { g_projectMode = false; g_projectRoot.clear(); OnBrowse(); return 0; }
        if (id == IDC_BTN_PROJECT && code == BN_CLICKED) { OnBrowseProject(); return 0; }
        if (id == IDC_CHK_CUSTOM && code == BN_CLICKED) { UpdateCustomTextboxState(); return 0; }
        if (id == IDC_CHK_STRENC && code == BN_CLICKED) { UpdateStringEncryptionDependents(); return 0; }
        if (id == IDC_CHK_STREXCL && code == BN_CLICKED) {
            BOOL c = (SendMessage(hChkStrExcl, BM_GETCHECK, 0, 0) == BST_CHECKED);
            BOOL strEncOn = (GetSelectedLang() == Lang::VB) && (SendMessage(hChkStrEnc, BM_GETCHECK, 0, 0) == BST_CHECKED);
            EnableWindow(hEditStrExcl, c && strEncOn);
            if (!c) SetWindowText(hEditStrExcl, L"");
            return 0;
        }
        if (id == IDC_BTN_EMBEDDED && code == BN_CLICKED) {
            g_symbolMode = SymbolMode::Embedded;
            ApplyMode();
            LogMessage(L">> Embedded mode", CLR_INFO);
            LogSymbolCounts(L"  loaded");
            InvalidateRect(hSegEmbedded, NULL, FALSE);
            InvalidateRect(hSegGenerate, NULL, FALSE);
            return 0;
        }
        if (id == IDC_BTN_GENERATE && code == BN_CLICKED) {
            g_symbolMode = SymbolMode::Generate;
            LogMessage(L">> Generate mode (click Refresh to run grabber)", CLR_INFO);
            InvalidateRect(hSegEmbedded, NULL, FALSE);
            InvalidateRect(hSegGenerate, NULL, FALSE);
            return 0;
        }
        if (id == IDC_BTN_SHOWLOG && code == BN_CLICKED) {
            wstring folder = !g_lastRunLogFolder.empty() ? g_lastRunLogFolder : getLogsDir();
            if (!folder.empty()) ShellExecuteW(hwnd, L"open", folder.c_str(), NULL, NULL, SW_SHOWNORMAL);
            return 0;
        }
        if (id == IDC_BTN_REFRESH && code == BN_CLICKED) {
            if (g_symbolMode == SymbolMode::Generate) OnGenerateFromSystem();
            else OnRefreshSymbols();
            return 0;
        }
        if (id == IDC_LANG_COMBO && code == CBN_SELCHANGE) {
            if (g_projectMode) LogMessage(L"NOTE: project source discovery will use the newly selected language.", CLR_WARN);
            else SetWindowText(hEditPath, L"");
            EnableWindow(hBtnObfuscate, FALSE);
            Lang lang = GetSelectedLang();
            EnableWindow(hChkControls, lang == Lang::VB);
            EnableWindow(hChkPublic, lang != Lang::Cpp);
            BOOL isCpp = (lang == Lang::Cpp);
            EnableWindow(hChkMacros, isCpp); EnableWindow(hChkLabels, isCpp);
            EnableWindow(hChkOperators, isCpp); EnableWindow(hChkNamespaces, isCpp);
            EnableWindow(hChkTypedefs, isCpp); EnableWindow(hChkTemplates, isCpp);
            EnableWindow(hChkPrecomp, isCpp);
            BOOL isVB = (lang == Lang::VB);
            for (HWND h : { hChkDeadCode, hChkMix, hCmbCount, hChkStrEnc })
                EnableWindow(h, TRUE);
            EnableWindow(hChkSkipExternal, isVB);
            if (!isVB) {
                SendMessage(hChkSkipExternal, BM_SETCHECK, BST_UNCHECKED, 0);
            }
            UpdateStringEncryptionDependents();
            LogMessage(wstring(L">> ") + langName(lang), CLR_INFO);
            return 0;
        }
        if ((id == IDC_CHK_O0O || id == IDC_CHK_VWV || id == IDC_CHK_I1L) && code == BN_CLICKED) {
            HWND clicked = (id == IDC_CHK_O0O) ? hChkO0o : (id == IDC_CHK_VWV) ? hChkVWV : hChkI1L;
            if (SendMessage(clicked, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                for (HWND h : { hChkO0o, hChkVWV, hChkI1L }) if (h != clicked) SendMessage(h, BM_SETCHECK, BST_UNCHECKED, 0);
            }
            else SendMessage(clicked, BM_SETCHECK, BST_CHECKED, 0);
            return 0;
        }
        return 0;
    }

    case WM_DESTROY: {
        KillTimer(hwnd, 1);
        DeleteObject(hFontUI); DeleteObject(hFontMono); DeleteObject(hFontMonoSmall);
        DeleteObject(hFontBold); DeleteObject(hFontTitle); DeleteObject(hFontSmall); DeleteObject(hFontSection); DeleteObject(hFontTiny);
        PostQuitMessage(0); return 0;
    }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// Always request elevation before initializing the application UI or touching protected paths.
// If the user declines the UAC prompt, the unelevated process exits without starting the app.
static bool IsCurrentProcessElevated() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    TOKEN_ELEVATION elevation = {};
    DWORD returned = 0;
    const BOOL ok = GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &returned);
    CloseHandle(token);
    return ok && elevation.TokenIsElevated != 0;
}

static wstring QuoteCommandLineArgument(const wstring& arg) {
    if (arg.find_first_of(L" \t\n\v\"") == wstring::npos) return arg;
    wstring out = L"\"";
    size_t backslashes = 0;
    for (wchar_t ch : arg) {
        if (ch == L'\\') { ++backslashes; continue; }
        if (ch == L'\"') {
            out.append(backslashes * 2 + 1, L'\\');
            out.push_back(L'\"');
            backslashes = 0;
            continue;
        }
        out.append(backslashes, L'\\');
        backslashes = 0;
        out.push_back(ch);
    }
    out.append(backslashes * 2, L'\\');
    out.push_back(L'\"');
    return out;
}

static bool RelaunchSelfElevated() {
    wchar_t exePath[32768] = {};
    const DWORD length = GetModuleFileNameW(nullptr, exePath, static_cast<DWORD>(_countof(exePath)));
    if (length == 0 || length >= _countof(exePath)) {
        MessageBoxW(nullptr, L"Windows could not determine the application's executable path, so administrator elevation could not be requested.", L"Administrator permission required", MB_OK | MB_ICONERROR);
        return false;
    }

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    wstring parameters;
    if (argv) {
        for (int i = 1; i < argc; ++i) {
            if (!parameters.empty()) parameters += L" ";
            parameters += QuoteCommandLineArgument(argv[i]);
        }
        LocalFree(argv);
    }

    const HINSTANCE result = ShellExecuteW(nullptr, L"runas", exePath,
        parameters.empty() ? nullptr : parameters.c_str(), nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(result) <= 32) {
        const DWORD error = static_cast<DWORD>(reinterpret_cast<INT_PTR>(result));
        wstring message = L"The application could not be restarted with administrator privileges.\n\nWindows error code: " + to_wstring(error);
        if (error == ERROR_CANCELLED) message += L"\n\nThe UAC request was declined or cancelled.";
        MessageBoxW(nullptr, message.c_str(), L"Administrator permission required", MB_OK | MB_ICONERROR);
        return false;
    }
    return true;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    if (!IsCurrentProcessElevated()) {
        RelaunchSelfElevated();
        return 0;
    }
    g_uiThreadId = GetCurrentThreadId();
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    ApplyMode();

    INITCOMMONCONTROLSEX iccex = { sizeof(iccex), ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&iccex);
    RegisterCustomButtonClasses(hInstance);

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"VBObfuscatorWindow";
    wc.hbrBackground = CreateSolidBrush(CLR_BG);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);

    RegisterClassEx(&wc);
    hWndMain = CreateWindowEx(WS_EX_COMPOSITED | WS_EX_APPWINDOW, L"VBObfuscatorWindow",
        L"Obfuscator", WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        CW_USEDEFAULT, CW_USEDEFAULT, 840, 880, NULL, NULL, hInstance, NULL);
    ShowWindow(hWndMain, nCmdShow);
    UpdateWindow(hWndMain);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return (int)msg.wParam;
}