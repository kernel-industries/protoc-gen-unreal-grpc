#include "options.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace unreal_grpc
{
namespace
{

std::string Trim(std::string s)
{
	const auto not_space = [](unsigned char c) { return !std::isspace(c); };
	s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
	s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
	return s;
}

std::string StripSlashes(std::string s)
{
	while (!s.empty() && (s.front() == '/' || s.front() == '\\'))
	{
		s.erase(s.begin());
	}
	while (!s.empty() && (s.back() == '/' || s.back() == '\\'))
	{
		s.pop_back();
	}
	std::replace(s.begin(), s.end(), '\\', '/');
	return s;
}

bool ParseBool(const std::string& value, bool* out_value)
{
	std::string lower = value;
	std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) {
		return static_cast<char>(std::tolower(c));
	});
	if (lower == "1" || lower == "true" || lower == "yes" || lower == "on")
	{
		*out_value = true;
		return true;
	}
	if (lower == "0" || lower == "false" || lower == "no" || lower == "off")
	{
		*out_value = false;
		return true;
	}
	return false;
}

} // namespace

std::string GeneratorOptions::ApiPrefixWithSpace() const
{
	return api_macro.empty() ? std::string() : (api_macro + " ");
}

std::string GeneratorOptions::JoinPublicPath(const std::string& filename) const
{
	return public_dir.empty() ? filename : (public_dir + "/" + filename);
}

std::string GeneratorOptions::JoinPrivatePath(const std::string& filename) const
{
	return private_dir.empty() ? filename : (private_dir + "/" + filename);
}

std::string GeneratorOptions::JoinProtoInclude(const std::string& proto_header) const
{
	return proto_include_prefix.empty() ? proto_header : (proto_include_prefix + "/" + proto_header);
}

bool ParseOptions(const std::string& parameter, GeneratorOptions* out_options, std::string* error)
{
	if (!out_options)
	{
		if (error)
		{
			*error = "Internal error: null options pointer";
		}
		return false;
	}

	if (parameter.empty())
	{
		return true;
	}

	std::stringstream ss(parameter);
	std::string item;
	while (std::getline(ss, item, ','))
	{
		item = Trim(item);
		if (item.empty())
		{
			continue;
		}

		const std::size_t eq = item.find('=');
		if (eq == std::string::npos)
		{
			if (error)
			{
				*error = "Invalid unreal_grpc option (expected key=value): " + item;
			}
			return false;
		}

		const std::string key = Trim(item.substr(0, eq));
		const std::string value = Trim(item.substr(eq + 1));

		if (key == "prefix")
		{
			if (value.empty())
			{
				if (error)
				{
					*error = "Option 'prefix' cannot be empty";
				}
				return false;
			}
			out_options->prefix = value;
		}
		else if (key == "api")
		{
			out_options->api_macro = value;
		}
		else if (key == "public_dir")
		{
			out_options->public_dir = StripSlashes(value);
		}
		else if (key == "private_dir")
		{
			out_options->private_dir = StripSlashes(value);
		}
		else if (key == "proto_include_prefix")
		{
			out_options->proto_include_prefix = StripSlashes(value);
		}
		else if (key == "pre_grpc_include")
		{
			out_options->pre_grpc_include = value;
		}
		else if (key == "post_grpc_include")
		{
			out_options->post_grpc_include = value;
		}
		else if (key == "expected_future_include")
		{
			out_options->expected_future_include = value;
		}
		else if (key == "emit_client")
		{
			if (!ParseBool(value, &out_options->emit_client))
			{
				if (error)
				{
					*error = "Invalid boolean value for 'emit_client': " + value;
				}
				return false;
			}
		}
		else if (key == "emit_service")
		{
			if (!ParseBool(value, &out_options->emit_service))
			{
				if (error)
				{
					*error = "Invalid boolean value for 'emit_service': " + value;
				}
				return false;
			}
		}
		else
		{
			if (error)
			{
				*error = "Unknown unreal_grpc option: " + key;
			}
			return false;
		}
	}

	return true;
}

} // namespace unreal_grpc
