#include "naming.h"

#include <cctype>
#include <unordered_set>
#include <vector>

namespace unreal_grpc
{
namespace
{

std::string StripProtoSuffix(std::string path)
{
	const std::string suffix = ".proto";
	if (path.size() >= suffix.size() && path.compare(path.size() - suffix.size(), suffix.size(), suffix) == 0)
	{
		path.erase(path.size() - suffix.size());
	}
	return path;
}

std::string Basename(const std::string& path)
{
	const std::size_t slash = path.find_last_of("/\\");
	return slash == std::string::npos ? path : path.substr(slash + 1);
}

// Converts snake_case or lowerCamelCase into PascalCase, preserving trailing digit suffixes like "Int_32" -> "Int_32"
// when the input already uses mixed-case underscore naming.
std::string ToPascalIdentifier(const std::string& raw)
{
	if (raw.empty())
	{
		return raw;
	}

	bool has_upper = false;
	for (unsigned char c : raw)
	{
		if (std::isupper(c))
		{
			has_upper = true;
			break;
		}
	}

	// If the identifier already has uppercase characters (e.g. "Int_32", "UnsignedInt_64", "accountId"),
	// capitalize the first character and preserve internal structure.
	if (has_upper)
	{
		std::string result = raw;
		result[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[0])));
		return result;
	}

	// Pure lowercase / snake_case: capitalize each underscore-delimited segment.
	std::string result;
	result.reserve(raw.size());
	bool cap_next = true;
	for (unsigned char c : raw)
	{
		if (c == '_')
		{
			cap_next = true;
			continue;
		}
		result.push_back(cap_next ? static_cast<char>(std::toupper(c)) : static_cast<char>(c));
		cap_next = false;
	}
	return result.empty() ? raw : result;
}

std::string FlattenedName(const google::protobuf::Descriptor* desc)
{
	std::vector<std::string> parts;
	for (const google::protobuf::Descriptor* cur = desc; cur != nullptr; cur = cur->containing_type())
	{
		parts.emplace_back(cur->name());
	}
	std::string out;
	for (auto it = parts.rbegin(); it != parts.rend(); ++it)
	{
		if (!out.empty())
		{
			out += "_";
		}
		out += *it;
	}
	return out;
}

std::string FlattenedName(const google::protobuf::EnumDescriptor* desc)
{
	std::string out;
	if (desc->containing_type() != nullptr)
	{
		out = FlattenedName(desc->containing_type()) + "_";
	}
	out += std::string(desc->name());
	return out;
}

std::string QualifiedCppScope(const google::protobuf::FileDescriptor* file)
{
	const std::string pkg(file->package());
	if (pkg.empty())
	{
		return "::";
	}
	std::string out = "::";
	for (char c : pkg)
	{
		if (c == '.')
		{
			out += "::";
		}
		else
		{
			out.push_back(c);
		}
	}
	out += "::";
	return out;
}

std::string NestedCppPrefix(const google::protobuf::Descriptor* desc)
{
	std::vector<std::string> parts;
	for (const google::protobuf::Descriptor* cur = desc; cur != nullptr; cur = cur->containing_type())
	{
		parts.emplace_back(cur->name());
	}
	std::string out = QualifiedCppScope(desc->file());
	for (auto it = parts.rbegin(); it != parts.rend(); ++it)
	{
		if (it != parts.rbegin())
		{
			out += "_";
		}
		out += *it;
	}
	return out;
}

bool IsCppKeyword(const std::string& name)
{
	// Matches protoc's C++ generator keyword reservation list.
	static const std::unordered_set<std::string> kKeywords = {
		"alignas",   "alignof",   "and",       "and_eq",   "asm",       "auto",       "bitand",
		"bitor",     "bool",      "break",     "case",     "catch",     "char",       "char8_t",
		"char16_t",  "char32_t",  "class",     "compl",    "concept",   "const",      "consteval",
		"constexpr", "constinit", "const_cast","continue", "co_await",  "co_return",  "co_yield",
		"decltype",  "default",   "delete",    "do",       "double",    "dynamic_cast","else",
		"enum",      "explicit",  "export",    "extern",   "false",     "float",      "for",
		"friend",    "goto",      "if",        "inline",   "int",       "long",       "mutable",
		"namespace", "new",       "noexcept",  "not",      "not_eq",    "nullptr",    "operator",
		"or",        "or_eq",     "private",   "protected","public",    "register",   "reinterpret_cast",
		"requires",  "return",    "short",     "signed",   "sizeof",    "static",     "static_assert",
		"static_cast","struct",   "switch",    "template", "this",      "thread_local","throw",
		"true",      "try",       "typedef",   "typeid",   "typename",  "union",      "unsigned",
		"using",     "virtual",   "void",      "volatile", "wchar_t",   "while",      "xor",
		"xor_eq",    "NULL"
	};
	return kKeywords.find(name) != kKeywords.end();
}

} // namespace

bool IsWellKnownProtoFile(const google::protobuf::FileDescriptor* file)
{
	if (!file)
	{
		return false;
	}
	const std::string name(file->name());
	return name.rfind("google/protobuf/", 0) == 0;
}

bool IsTimestampMessage(const google::protobuf::Descriptor* desc)
{
	return desc != nullptr && std::string(desc->full_name()) == "google.protobuf.Timestamp";
}

bool IsEmptyMessage(const google::protobuf::Descriptor* desc)
{
	return desc != nullptr && std::string(desc->full_name()) == "google.protobuf.Empty";
}

std::string ProtoFileBasePath(const google::protobuf::FileDescriptor* file)
{
	return StripProtoSuffix(std::string(file->name()));
}

std::string FileStemPascalCase(const google::protobuf::FileDescriptor* file)
{
	return ToPascalIdentifier(Basename(ProtoFileBasePath(file)));
}

std::string UnrealFieldName(const google::protobuf::FieldDescriptor* field)
{
	return ToPascalIdentifier(std::string(field->name()));
}

std::string ProtoCppFieldName(const google::protobuf::FieldDescriptor* field)
{
	std::string lower(field->name());
	for (char& c : lower)
	{
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	if (IsCppKeyword(lower))
	{
		lower.push_back('_');
	}
	return lower;
}

std::string ProtoCppQualifiedName(const google::protobuf::Descriptor* desc)
{
	return NestedCppPrefix(desc);
}

std::string ProtoCppQualifiedName(const google::protobuf::EnumDescriptor* desc)
{
	if (desc->containing_type() != nullptr)
	{
		return ProtoCppQualifiedName(desc->containing_type()) + "_" + std::string(desc->name());
	}
	return QualifiedCppScope(desc->file()) + std::string(desc->name());
}

std::string ProtoCppQualifiedName(const google::protobuf::ServiceDescriptor* desc)
{
	return QualifiedCppScope(desc->file()) + std::string(desc->name());
}

std::string UnrealStructName(const google::protobuf::Descriptor* desc, const GeneratorOptions& opts)
{
	if (IsTimestampMessage(desc))
	{
		return "FDateTime";
	}
	return "F" + opts.prefix + "_" + FlattenedName(desc);
}

std::string UnrealEnumName(const google::protobuf::EnumDescriptor* desc, const GeneratorOptions& opts)
{
	return "E" + opts.prefix + "_" + FlattenedName(desc);
}

std::string UnrealClientClassName(const google::protobuf::ServiceDescriptor* desc, const GeneratorOptions& opts)
{
	return "F" + opts.prefix + "Client_" + std::string(desc->name());
}

std::string UnrealServiceClassName(const google::protobuf::ServiceDescriptor* desc, const GeneratorOptions& opts)
{
	return "F" + opts.prefix + "Service_" + std::string(desc->name());
}

std::string TypesHeaderStem(const google::protobuf::FileDescriptor* file, const GeneratorOptions& opts)
{
	return opts.prefix + "Types_" + FileStemPascalCase(file);
}

std::string TypesHeaderFilename(const google::protobuf::FileDescriptor* file, const GeneratorOptions& opts)
{
	return TypesHeaderStem(file, opts) + ".h";
}

std::string ConvertHeaderFilename(const google::protobuf::FileDescriptor* file, const GeneratorOptions& opts)
{
	return opts.prefix + "Convert_" + FileStemPascalCase(file) + ".h";
}

std::string ConvertSourceFilename(const google::protobuf::FileDescriptor* file, const GeneratorOptions& opts)
{
	return opts.prefix + "Convert_" + FileStemPascalCase(file) + ".cpp";
}

std::string ClientHeaderFilename(const google::protobuf::ServiceDescriptor* service, const GeneratorOptions& opts)
{
	return opts.prefix + "Client_" + std::string(service->name()) + ".h";
}

std::string ClientSourceFilename(const google::protobuf::ServiceDescriptor* service, const GeneratorOptions& opts)
{
	return opts.prefix + "Client_" + std::string(service->name()) + ".cpp";
}

std::string ServiceHeaderFilename(const google::protobuf::ServiceDescriptor* service, const GeneratorOptions& opts)
{
	return opts.prefix + "Service_" + std::string(service->name()) + ".h";
}

std::string ServiceSourceFilename(const google::protobuf::ServiceDescriptor* service, const GeneratorOptions& opts)
{
	return opts.prefix + "Service_" + std::string(service->name()) + ".cpp";
}

std::string UnrealEnumUnderlyingType(const google::protobuf::EnumDescriptor* desc)
{
	(void)desc;
	return "int32";
}

bool IsOptionalUnrealField(const google::protobuf::FieldDescriptor* field)
{
	if (field->is_repeated() || field->is_map())
	{
		return false;
	}
	// Proto3 explicit presence: all singular message fields (including google.protobuf.Timestamp) and
	// proto3 `optional` scalar/enum fields.
	return field->has_presence();
}

std::string UnrealElementType(const google::protobuf::FieldDescriptor* field, const GeneratorOptions& opts)
{
	using FT = google::protobuf::FieldDescriptor;
	switch (field->type())
	{
		case FT::TYPE_DOUBLE:
			return "double";
		case FT::TYPE_FLOAT:
			return "float";
		case FT::TYPE_INT64:
		case FT::TYPE_SINT64:
		case FT::TYPE_SFIXED64:
			return "int64";
		case FT::TYPE_UINT64:
		case FT::TYPE_FIXED64:
			return "uint64";
		case FT::TYPE_INT32:
		case FT::TYPE_SINT32:
		case FT::TYPE_SFIXED32:
			return "int32";
		case FT::TYPE_UINT32:
		case FT::TYPE_FIXED32:
			return "uint32";
		case FT::TYPE_BOOL:
			return "bool";
		case FT::TYPE_STRING:
			return "FString";
		case FT::TYPE_BYTES:
			return "TArray<uint8>";
		case FT::TYPE_ENUM:
			return UnrealEnumName(field->enum_type(), opts);
		case FT::TYPE_MESSAGE:
			return UnrealStructName(field->message_type(), opts);
		default:
			return "int32";
	}
}

std::string UnrealFieldType(const google::protobuf::FieldDescriptor* field, const GeneratorOptions& opts)
{
	if (field->is_map())
	{
		const google::protobuf::Descriptor* entry = field->message_type();
		const std::string key_type = UnrealElementType(entry->FindFieldByName("key"), opts);
		const std::string val_type = UnrealElementType(entry->FindFieldByName("value"), opts);
		return "TMap<" + key_type + ", " + val_type + ">";
	}
	const std::string elem = UnrealElementType(field, opts);
	if (field->is_repeated())
	{
		return "TArray<" + elem + ">";
	}
	if (IsOptionalUnrealField(field))
	{
		return "TOptional<" + elem + ">";
	}
	return elem;
}

std::string UnrealFieldDefaultInitializer(const google::protobuf::FieldDescriptor* field, const GeneratorOptions& opts)
{
	if (field->is_map() || field->is_repeated() || IsOptionalUnrealField(field))
	{
		return std::string();
	}
	using FT = google::protobuf::FieldDescriptor;
	switch (field->type())
	{
		case FT::TYPE_DOUBLE:
			return " = 0.0";
		case FT::TYPE_FLOAT:
			return " = 0.0f";
		case FT::TYPE_INT64:
		case FT::TYPE_SINT64:
		case FT::TYPE_SFIXED64:
		case FT::TYPE_UINT64:
		case FT::TYPE_FIXED64:
		case FT::TYPE_INT32:
		case FT::TYPE_SINT32:
		case FT::TYPE_SFIXED32:
		case FT::TYPE_UINT32:
		case FT::TYPE_FIXED32:
			return " = 0";
		case FT::TYPE_BOOL:
			return " = false";
		case FT::TYPE_ENUM:
		{
			const google::protobuf::EnumDescriptor* ed = field->enum_type();
			if (ed && ed->value_count() > 0)
			{
				const google::protobuf::EnumValueDescriptor* def_val = ed->FindValueByNumber(0);
				if (!def_val)
				{
					def_val = ed->value(0);
				}
				return " = " + UnrealEnumName(ed, opts) + "::" + std::string(def_val->name());
			}
			return std::string();
		}
		default:
			return std::string();
	}
}

} // namespace unreal_grpc
