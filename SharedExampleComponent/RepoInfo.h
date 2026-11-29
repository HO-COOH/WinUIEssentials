#pragma once

namespace winrt::Windows::Data::Json
{
	struct JsonObject;
}

struct RepoInfo
{
	int Stars{};
	int Forks{};
	int Issues{};
	winrt::hstring UpdatedAt;

	RepoInfo(winrt::Windows::Data::Json::JsonObject const& json);
};