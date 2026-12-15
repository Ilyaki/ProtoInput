#include "Profiles.h"
#include <iostream>
#include <fstream>
#include <Windows.h>

namespace ProtoHost
{

std::filesystem::path GetProfilesFolderPath()
{
	static std::filesystem::path folderPath;

	if (static bool init = true; init)
	{
		init = false;

		wchar_t pathchars[MAX_PATH];
		GetModuleFileNameW(NULL, pathchars, MAX_PATH);
		std::wstring exeFolder = pathchars;
		size_t pos = exeFolder.find_last_of(L"\\");
		if (pos != std::string::npos)
			exeFolder = exeFolder.substr(0, pos + 1);

		folderPath = std::filesystem::path(exeFolder);
		folderPath /= "Handlers";

		std::filesystem::create_directory(folderPath);
	}

	return folderPath;
}

inline std::filesystem::path GetFilePath(const std::string& filename)
{
	// return GetProfilesFolderPath() / (filename + ".json");
	return GetProfilesFolderPath() / (filename);
}



int ParseNucleusKey(const std::string& line)
{
	const std::string prefix = "Nucleus.Key.";
	const auto pos = line.find(prefix);
	if (pos == std::string::npos)
		return 0;

	const auto start = pos + prefix.size();
	const auto end = line.find_first_of("),; \t\r\n", start);
	const std::string name = line.substr(
		start,
		end == std::string::npos ? std::string::npos : end - start
	);

	for (const auto& [keyName, keyCode] : nucleusKeys)
	{
		if (name == keyName)
			return keyCode;
	}

	return 0;
}

std::string SaveNucleusKey(int keyCode)
{
	for (const auto& [keyName, code] : nucleusKeys)
	{
		if (keyCode == code)
			return "Nucleus.Key." + keyName;
	}

	// Preserve codes that aren't in the symbolic-name table.
	std::ostringstream result;
	result << "Nucleus.Key.0x"
		<< std::hex << std::uppercase
		<< std::setfill('0') << std::setw(2)
		<< keyCode;
	return result.str();
}

std::string wstr2s(const std::wstring& s)
{
	int len;
	int slength = (int)s.length() + 1;
	len = WideCharToMultiByte(CP_ACP, 0, s.c_str(), slength, 0, 0, 0, 0);
	char* buf = new char[len];
	WideCharToMultiByte(CP_ACP, 0, s.c_str(), slength, buf, len, 0, 0);
	std::string r(buf);
	delete[] buf;
	return r;
}

std::wstring s2wstr(const std::string& s)
{
	int len;
	int slength = (int)s.length() + 1;
	len = MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, 0, 0);
	wchar_t* buf = new wchar_t[len];
	MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, buf, len);
	std::wstring r(buf);
	delete[] buf;
	return r;
}

void Profile::SaveToFile(
	const Profile& data,
	const std::string& name,
	bool NewHandler)
{
	const auto path = GetFilePath(name);
	bool OnLockFound = false;
	bool OnUnlockFound = false;
	bool GamePlayFound = false;
	bool Focusmessageloopfound = false;

	std::string startargss = wstr2s(startargs.c_str());


	if (NewHandler)
	{
		std::ofstream file(path, std::ios::out | std::ios::trunc);
		if (!file)
		{
			MessageBoxA(NULL, "Failed to open file", "Error", MB_OK);
			return;
		}
		file << "//ProtoInputHost profile\n";
		file << "\n";
		file << "Game.StartArguments = \"" << startargss.c_str() << "\";";
		file << "\n";
		file << "//Injection\n";
		if (selectedRuntimeInjectionType == RuntimeInjectionType::REMOTE_LOAD_LIBRARY_INJECTION)
		{ 
			file << "Game.ProtoInput.InjectStartup = false;\n";
			file << "Game.ProtoInput.InjectRuntime_RemoteLoadMethod = true;\n";
			file << "Game.ProtoInput.InjectRuntime_EasyHookMethod = false;\n";
			file << "Game.ProtoInput.InjectRuntime_EasyHookStealthMethod = false;\n";
		}
		else if (selectedRuntimeInjectionType == RuntimeInjectionType::EASYHOOK_INJECTION)
		{
			file << "Game.ProtoInput.InjectStartup = false;\n";
			file << "Game.ProtoInput.InjectRuntime_RemoteLoadMethod = false;\n";
			file << "Game.ProtoInput.InjectRuntime_EasyHookMethod = true;\n";
			file << "Game.ProtoInput.InjectRuntime_EasyHookStealthMethod = false;\n";
		}
		else if (selectedRuntimeInjectionType == RuntimeInjectionType::EASYHOOK_STEALTH_INJECTION)
		{
			file << "Game.ProtoInput.InjectStartup = false;\n";
			file << "Game.ProtoInput.InjectRuntime_RemoteLoadMethod = false;\n";
			file << "Game.ProtoInput.InjectRuntime_EasyHookMethod = false;\n";
			file << "Game.ProtoInput.InjectRuntime_EasyHookStealthMethod = true;\n";
		}
		file << "\n";
		file << "//Hooks\n";
		for (const auto& hook : data.hooks)
		{
			file << hook.name << " = "
				<< (hook.enabled ? "true" : "false")
				<< ";\n";
		}
		file << "\n";
		file << "//Message Filters\n";
		for (const auto& filter : data.messageFilters)
		{
			file << filter.name << " = "
				<< (filter.enabled ? "true" : "false")
				<< ";\n";
		}
		file << "\n";
		file << "//Other Options\n";
		for (const auto& option : data.JsBoolValues)
		{
			file << option.first << " = "
				<< (*option.second ? "true" : "false")
				<< ";\n";
		}

		for (const auto& [name, value] : data.JsIntValues)
		{
			file << name << " = " << *value << ";\n";
		}

		file << "\n";
		file << "// Translation mapping\n";

		const auto writeNucleusKey = [&file](const char* name, int keyCode)
			{
				file << name << " = " << SaveNucleusKey(keyCode) << ";\n";
			};

		writeNucleusKey("Game.ProtoInput.TranslateXButtonA", data.XinputtoMKBAkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonB", data.XinputtoMKBBkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonX", data.XinputtoMKBXkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonY", data.XinputtoMKBYkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonRS", data.XinputtoMKBRSkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonLS", data.XinputtoMKBLSkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonRight", data.XinputtoMKBrightkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonLeft", data.XinputtoMKBleftkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonUp", data.XinputtoMKBupkey);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonDown", data.XinputtoMKBdownkey);
		writeNucleusKey("Game.ProtoInput.TranslateXStickR", data.XinputtoMKBstickR);
		writeNucleusKey("Game.ProtoInput.TranslateXStickL", data.XinputtoMKBstickL);
		writeNucleusKey("Game.ProtoInput.TranslateXStickRight", data.XinputtoMKBstickright);
		writeNucleusKey("Game.ProtoInput.TranslateXStickLeft", data.XinputtoMKBstickleft);
		writeNucleusKey("Game.ProtoInput.TranslateXStickUp", data.XinputtoMKBstickup);
		writeNucleusKey("Game.ProtoInput.TranslateXStickDown", data.XinputtoMKBstickdown);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonOption", data.XinputtoMKBoption);
		writeNucleusKey("Game.ProtoInput.TranslateXButtonStart", data.XinputtoMKBstart);

		file << "\n//Blocked Messages\n";
		file << "Game.ProtoInput.BlockedMessages = [";

		for (std::size_t i = 0; i < data.blockedMessages.size(); ++i)
		{
			if (i != 0)
				file << ", ";

			file << "0x"
				<< std::hex << std::nouppercase
				<< std::setfill('0') << std::setw(4)
				<< data.blockedMessages[i]
				<< std::dec;
		}

		file << "];\n\n";
		file << "Game.Play = function() {\n";
		file << "};\n\n";

		GamePlayFound = true;
		OnLockFound = true;
		OnUnlockFound = true;

		file << "Game.ProtoInput.OnInputLocked = function() {\n";
		file << "	for (var i = 0; i < PlayerList.Count; i++) {\n";

		file << "		var player = PlayerList[i];\n";
		for (const auto& hook : data.hooks)
		{
			if (data.HookOnlock[hook.id])
			{ 
				file << "		ProtoInput.InstallHook(player.ProtoInputInstanceHandle, ProtoInput.Values." << hook.uiLabel << "HookID);\n";
			}
		}
		for (const auto& filter : data.messageFilters)
		{
			if (data.MessageFilterOnlock[filter.id])
			{
				if (filter.uiLabel == "PointerMessageTranslator")
					file << "		ProtoInput.EnableMessageFilter(player.ProtoInputInstanceHandle, ProtoInput.Values." << filter.uiLabel << "ID);\n";
				else
					file << "		ProtoInput.EnableMessageFilter(player.ProtoInputInstanceHandle, ProtoInput.Values." << filter.uiLabel << "FilterID);\n";
			}
		}

		if (data.FocusLoopOnLock)
		{
			file << "\n";
			file << "		ProtoInput.StartFocusMessageLoop(player.ProtoInputInstanceHandle, "
				<< data.focuslooptimer << ", "
				<< (data.focusLoopSendWM_ACTIVATE ? "true" : "false") << ", "
				<< (data.focusLoopSendWM_ACTIVATEAPP ? "true" : "false") << ", "
				<< (data.focusLoopSendWM_NCACTIVATE ? "true" : "false") << ", "
				<< (data.focusLoopSendWM_SETFOCUS ? "true" : "false") << ", "
				<< (data.focusLoopSendWM_MOUSEACTIVATE ? "true" : "false") << ");\n";

			file << "		System.Threading.Thread.Sleep(1000);\n";
			file << "		ProtoInput.StopFocusMessageLoop(player.ProtoInputInstanceHandle);\n";
		}
		file << "	}\n";
		file << "};\n\n";

		file << "Game.ProtoInput.OnInputUnlocked = function() {\n";
		file << "	for (var i = 0; i < PlayerList.Count; i++) {\n";

		file << "		var player = PlayerList[i];\n";
		for (const auto& hook : data.hooks)
		{
			if (data.HookOnlock[hook.id])
			{
				file << "		ProtoInput.UninstallHook(player.ProtoInputInstanceHandle, ProtoInput.Values." << hook.uiLabel << "HookID);\n";
			}
		}
		for (const auto& filter : data.messageFilters)
		{
			if (data.MessageFilterOnlock[filter.id])
			{
				if (filter.uiLabel == "PointerMessageTranslator")
					file << "		ProtoInput.DisableMessageFilter(player.ProtoInputInstanceHandle, ProtoInput.Values." << filter.uiLabel << "ID);\n";
				else 
					file << "		ProtoInput.DisableMessageFilter(player.ProtoInputInstanceHandle, ProtoInput.Values." << filter.uiLabel << "FilterID);\n";
				
			}
		}
		file << "	}\n";
		file << "};\n\n";

		return;
	}

	// Read first, before opening the file for writing.
	std::ifstream input(path);
	if (!input)
	{
		MessageBoxA(NULL, "Failed to open file", "Error", MB_OK);
		return;
	}

	//hooks
	std::unordered_map<std::string, bool> hookValues;
	for (const auto& hook : data.hooks)
		hookValues[hook.name] = hook.enabled;
	std::unordered_set<std::string> foundInstallHooks;
	//messagefilter
	std::unordered_map<std::string, bool> messageFilterValues;
	for (const auto& filter : data.messageFilters)
	{
		messageFilterValues[filter.name] = filter.enabled;
	}

	std::vector<std::string> lines;
	std::string line;

	std::unordered_set<std::string> foundKeys;

	//message blocks prepare
	std::ostringstream blockedMessagesValue;
	blockedMessagesValue << "[";

	for (std::size_t i = 0; i < data.blockedMessages.size(); ++i)
	{
		if (i != 0)
			blockedMessagesValue << ", ";

		blockedMessagesValue << "0x"
			<< std::hex << std::nouppercase
			<< std::setfill('0') << std::setw(4)
			<< data.blockedMessages[i];
	}



	blockedMessagesValue << "]";
	const std::string serializedBlockedMessages = blockedMessagesValue.str();
	const std::string blockedMessagesKey = "Game.ProtoInput.BlockedMessages";

	std::unordered_set<std::string> foundLockHooks;
	std::unordered_set<std::string> foundLockMessageFilters;

	const std::vector<std::pair<std::string, const int*>> nucleusKeyValues = {
	{"Game.ProtoInput.TranslateXButtonA", &data.XinputtoMKBAkey},
	{"Game.ProtoInput.TranslateXButtonB", &data.XinputtoMKBBkey},
	{"Game.ProtoInput.TranslateXButtonX", &data.XinputtoMKBXkey},
	{"Game.ProtoInput.TranslateXButtonY", &data.XinputtoMKBYkey},
	{"Game.ProtoInput.TranslateXButtonRS", &data.XinputtoMKBRSkey},
	{"Game.ProtoInput.TranslateXButtonLS", &data.XinputtoMKBLSkey},
	{"Game.ProtoInput.TranslateXButtonRight", &data.XinputtoMKBrightkey},
	{"Game.ProtoInput.TranslateXButtonLeft", &data.XinputtoMKBleftkey},
	{"Game.ProtoInput.TranslateXButtonUp", &data.XinputtoMKBupkey},
	{"Game.ProtoInput.TranslateXButtonDown", &data.XinputtoMKBdownkey},
	{"Game.ProtoInput.TranslateXStickR", &data.XinputtoMKBstickR},
	{"Game.ProtoInput.TranslateXStickL", &data.XinputtoMKBstickL},
	{"Game.ProtoInput.TranslateXStickRight", &data.XinputtoMKBstickright},
	{"Game.ProtoInput.TranslateXStickLeft", &data.XinputtoMKBstickleft},
	{"Game.ProtoInput.TranslateXStickUp", &data.XinputtoMKBstickup},
	{"Game.ProtoInput.TranslateXStickDown", &data.XinputtoMKBstickdown},
	{"Game.ProtoInput.TranslateXButtonOption", &data.XinputtoMKBoption},
	{"Game.ProtoInput.TranslateXButtonStart", &data.XinputtoMKBstart},
	};

	int lockfunction = 0;
	int unlockfunction = 0;
	while (std::getline(input, line))
	{
		bool skipLine = false;
		const auto equals = line.find('=');
		if (equals != std::string::npos)
		{
			// Trim whitespace around the setting name.
			const auto keyStart = line.find_first_not_of(" \t");
			const auto keyEnd = line.find_last_not_of(" \t", equals - 1);

			if (keyStart != std::string::npos && keyEnd != std::string::npos)
			{
				const std::string key =
					line.substr(keyStart, keyEnd - keyStart + 1);

				
				if (line.find("Game.StartArguments") != std::string::npos)
				{
					const auto quotePos = line.find('"');
					if (quotePos == std::string::npos)
						continue;

					const auto endQuotePos = line.find('"', quotePos + 1);
					if (endQuotePos == std::string::npos)
						continue;

					line.replace(quotePos + 1, endQuotePos - quotePos - 1, startargss);
				}

				if (line.find("Game.ProtoInput.InjectRuntime_RemoteLoadMethod") != std::string::npos)
				{
					auto valueStart = line.find_first_not_of(" \t", equals + 1);
					if (valueStart != std::string::npos)
					{
						auto valueEnd = line.find_first_of(" \t;", valueStart);
						if (valueEnd == std::string::npos)
							valueEnd = line.size();

						line.replace(
							valueStart,
							valueEnd - valueStart,
							selectedRuntimeInjectionType == RuntimeInjectionType::REMOTE_LOAD_LIBRARY_INJECTION ? "true" : "false"
						);
					}
				}
				if (line.find("Game.ProtoInput.InjectRuntime_EasyHookMethod") != std::string::npos)
				{
					auto valueStart = line.find_first_not_of(" \t", equals + 1);
					if (valueStart != std::string::npos)
					{
						auto valueEnd = line.find_first_of(" \t;", valueStart);
						if (valueEnd == std::string::npos)
							valueEnd = line.size();

						line.replace(
							valueStart,
							valueEnd - valueStart,
							selectedRuntimeInjectionType == RuntimeInjectionType::EASYHOOK_INJECTION ? "true" : "false"
						);
					}
				}
				if (line.find("Game.ProtoInput.InjectRuntime_EasyHookStealthMethod") != std::string::npos)
				{
					auto valueStart = line.find_first_not_of(" \t", equals + 1);
					if (valueStart != std::string::npos)
					{
						auto valueEnd = line.find_first_of(" \t;", valueStart);
						if (valueEnd == std::string::npos)
							valueEnd = line.size();

						line.replace(
							valueStart,
							valueEnd - valueStart,
							selectedRuntimeInjectionType == RuntimeInjectionType::EASYHOOK_STEALTH_INJECTION ? "true" : "false"
						);
					}
				}

				// In your existing line-processing loop, after extracting `key`:
				foundKeys.insert(key);
				//hooks
				const auto hook = hookValues.find(key);
				if (hook != hookValues.end())
				{
					auto valueStart = line.find_first_not_of(" \t", equals + 1);
					if (valueStart != std::string::npos)
					{
						auto valueEnd = line.find_first_of(" \t;", valueStart);
						if (valueEnd == std::string::npos)
							valueEnd = line.size();

						line.replace(
							valueStart,
							valueEnd - valueStart,
							hook->second ? "true" : "false"
						);
					}
				}

				//messagefilter
				const auto filter = messageFilterValues.find(key);
				if (filter != messageFilterValues.end())
				{
					auto valueStart = line.find_first_not_of(" \t", equals + 1);
					if (valueStart != std::string::npos)
					{
						auto valueEnd = line.find_first_of(" \t;", valueStart);
						if (valueEnd == std::string::npos)
							valueEnd = line.size();

						line.replace(
							valueStart,
							valueEnd - valueStart,
							filter->second ? "true" : "false"
						);
					}
				}

				// Single bool settings
				for (const auto& [name, valuePtr] : data.JsBoolValues)
				{
					if (key == name)
					{
						auto valueStart = line.find_first_not_of(" \t", equals + 1);
						if (valueStart != std::string::npos)
						{
							auto valueEnd = line.find_first_of(" \t;", valueStart);
							if (valueEnd == std::string::npos)
								valueEnd = line.size();

							line.replace(
								valueStart,
								valueEnd - valueStart,
								*valuePtr ? "true" : "false"
							);
						}
						break;
					}
				}

				// Single integer settings
				for (const auto& [name, valuePtr] : data.JsIntValues)
				{
					if (key == name)
					{
						const auto valueStart = line.find_first_not_of(" \t", equals + 1);
						if (valueStart != std::string::npos)
						{
							auto valueEnd = line.find_first_of(" \t;", valueStart);
							if (valueEnd == std::string::npos)
								valueEnd = line.size();

							line.replace(
								valueStart,
								valueEnd - valueStart,
								std::to_string(*valuePtr)
							);
						}
						break;
					}
				}

				//nucleus keys
				for (const auto& [name, valuePtr] : nucleusKeyValues)
				{
					if (key == name)
					{
						foundKeys.insert(key);

						const auto valueStart = line.find_first_not_of(" \t", equals + 1);
						if (valueStart != std::string::npos)
						{
							const auto valueEnd = line.find_first_of("; \t", valueStart);
							const auto length = valueEnd == std::string::npos
								? line.size() - valueStart
								: valueEnd - valueStart;

							line.replace(valueStart, length, SaveNucleusKey(*valuePtr));
						}
						break;
					}
				}

				// BlockedMessages setting
				if (key == blockedMessagesKey)
				{
					const auto valueStart = line.find_first_not_of(" \t", equals + 1);
					if (valueStart != std::string::npos)
					{
						const auto semicolon = line.find(';', valueStart);
						const auto valueLength = semicolon == std::string::npos
							? line.size() - valueStart
							: semicolon - valueStart;

						line.replace(valueStart, valueLength, serializedBlockedMessages);
					}
				}

				if (line.find("Game.Play") != std::string::npos)
				{
					GamePlayFound = true;
					// add missing lines messagefilter
					for (const auto& [key, value] : messageFilterValues)
					{
						if (foundKeys.find(key) == foundKeys.end() && value == true) //remove && value == true to add all missing lines
							lines.push_back(key + " = " + (value ? "true;" : "false;"));
					}
					// add missing lines hooks
					for (const auto& [key, value] : hookValues)
					{
						if (foundKeys.find(key) == foundKeys.end() && value == true) //remove && value == true to add all missing lines
							lines.push_back(key + " = " + (value ? "true;" : "false;"));
					}
					// add missing lines Other bools
					for (const auto& [key, valuePtr] : data.JsBoolValues)
					{
						if (foundKeys.find(key) == foundKeys.end() && *valuePtr == true) //remove && value == true to add all missing lines
						{
							lines.push_back(key + " = " + (*valuePtr ? "true;" : "false;"));
							foundKeys.insert(key);
						}
					}

					// Add missing integer settings
					if (data.TranslateMKBtoXinput || data.TranslateXinputtoMKB)
					{
						for (const auto& [name, valuePtr] : data.JsIntValues)
						{
							if (foundKeys.insert(name).second)
								lines.push_back(name + " = " + std::to_string(*valuePtr) + ";");
						}
					}
					//missing lines nucleus keys
					if (data.TranslateMKBtoXinput || data.TranslateXinputtoMKB)
					{
						for (const auto& [name, valuePtr] : nucleusKeyValues)
						{
							if (foundKeys.insert(name).second)
								lines.push_back(name + " = " + SaveNucleusKey(*valuePtr) + ";");
						}
					}
					// add missing lines Blocked Messages
					if (foundKeys.find(blockedMessagesKey) == foundKeys.end())
					{
						lines.push_back(
							blockedMessagesKey + " = " + serializedBlockedMessages + ";"
						);
						foundKeys.insert(blockedMessagesKey);
					}

				}



			}
		}
		if (lockfunction == 3) //inside lock function past the colon
		{
			OnLockFound = true;
			if (line.find("ProtoInput.InstallHook") != std::string::npos)
			{
				for (const auto& hook : data.hooks)
				{
					const std::string hookId =
						"ProtoInput.Values." + hook.uiLabel + "HookID";

					if (line.find(hookId) != std::string::npos)
					{
						foundLockHooks.insert(hook.uiLabel);
						if (!data.HookOnlock[hook.id])
							skipLine = true;
						break;
					}
				}
			}

			if (line.find("ProtoInput.EnableMessageFilter") != std::string::npos)
			{
				for (const auto& filter : data.messageFilters)
				{
					const std::string filterId =
						"ProtoInput.Values." + filter.uiLabel +
						(filter.uiLabel == "PointerMessageTranslator" ? "ID" : "FilterID");

					if (line.find(filterId) != std::string::npos)
					{
						foundLockMessageFilters.insert(filter.uiLabel);
						if (!data.MessageFilterOnlock[filter.id])
							skipLine = true;
						break;
					}
				}
			}

			if (line.find("FocusMessageLoop") != std::string::npos || line.find("System.Threading.Thread.Sleep") != std::string::npos)
			{
				if (!data.FocusLoopOnLock)
					skipLine = true;
				Focusmessageloopfound = true;
			}

			if (line.find('}') != std::string::npos)
			{
				for (const auto& hook : data.hooks)
				{
					if (data.HookOnlock[hook.id] &&
						foundLockHooks.insert(hook.uiLabel).second)
					{
						lines.push_back(
							"\t\tProtoInput.InstallHook(player.ProtoInputInstanceHandle, "
							"ProtoInput.Values." + hook.uiLabel + "HookID);"
						);
					}
				}

				for (const auto& filter : data.messageFilters)
				{
					if (data.MessageFilterOnlock[filter.id] &&
						foundLockMessageFilters.insert(filter.uiLabel).second)
					{
						if (filter.uiLabel == "PointerMessageTranslator")
						{
							lines.push_back(
								"\t\tProtoInput.EnableMessageFilter(player.ProtoInputInstanceHandle, "
								"ProtoInput.Values." + filter.uiLabel + "ID);"
							);
						}
						else
						{
							lines.push_back(
								"\t\tProtoInput.EnableMessageFilter(player.ProtoInputInstanceHandle, "
								"ProtoInput.Values." + filter.uiLabel + "FilterID);"
							);
						}
					}
				}
				if (data.FocusLoopOnLock && !Focusmessageloopfound)
				{
					std::ostringstream focusLoopLine;
					focusLoopLine
						<< "\t\tProtoInput.StartFocusMessageLoop("
						<< "player.ProtoInputInstanceHandle, "
						<< data.focuslooptimer << ", "
						<< (data.focusLoopSendWM_ACTIVATE ? "true" : "false") << ", "
						<< (data.focusLoopSendWM_NCACTIVATE ? "true" : "false") << ", "
						<< (data.focusLoopSendWM_ACTIVATEAPP ? "true" : "false") << ", "
						<< (data.focusLoopSendWM_SETFOCUS ? "true" : "false") << ", "
						<< (data.focusLoopSendWM_MOUSEACTIVATE ? "true" : "false")
						<< ");";

					lines.push_back(focusLoopLine.str());
					lines.push_back("\t\tSystem.Threading.Thread.Sleep(1000);");
					lines.push_back("\t\tProtoInput.StopFocusMessageLoop(player.ProtoInputInstanceHandle);");

				}

				lockfunction = 0;
			}
		}

		if (lockfunction == 6) //inside Unlock function past the colon
		{
			if (line.find("ProtoInput.UninstallHook") != std::string::npos)
			{
				for (const auto& hook : data.hooks)
				{
					const std::string hookId =
						"ProtoInput.Values." + hook.uiLabel + "HookID";

					if (line.find(hookId) != std::string::npos)
					{
						foundLockHooks.insert(hook.uiLabel);
						if (!data.HookOnlock[hook.id])
							skipLine = true;
						break;
					}
				}
			}

			if (line.find("ProtoInput.DisableMessageFilter") != std::string::npos)
			{
				for (const auto& filter : data.messageFilters)
				{
					const std::string filterId =
						"ProtoInput.Values." + filter.uiLabel +
						(filter.uiLabel == "PointerMessageTranslator" ? "ID" : "FilterID");

					if (line.find(filterId) != std::string::npos)
					{
						foundLockMessageFilters.insert(filter.uiLabel);
						if (!data.MessageFilterOnlock[filter.id])
							skipLine = true;
						break;
					}
				}
			}

			if (line.find('}') != std::string::npos)
			{
				for (const auto& hook : data.hooks)
				{
					if (data.HookOnlock[hook.id] &&
						foundLockHooks.insert(hook.uiLabel).second)
					{
						lines.push_back(
							"\t\tProtoInput.UninstallHook(player.ProtoInputInstanceHandle, "
							"ProtoInput.Values." + hook.uiLabel + "HookID);"
						);
					}
				}

				for (const auto& filter : data.messageFilters)
				{
					if (data.MessageFilterOnlock[filter.id] &&
						foundLockMessageFilters.insert(filter.uiLabel).second)
					{
						if (filter.uiLabel == "PointerMessageTranslator")

							lines.push_back(
								"\t\tProtoInput.DisableMessageFilter(player.ProtoInputInstanceHandle, "
								"ProtoInput.Values." + filter.uiLabel + "ID);"
							);
						else
						
							lines.push_back(
								"\t\tProtoInput.DisableMessageFilter(player.ProtoInputInstanceHandle, "
								"ProtoInput.Values." + filter.uiLabel + "FilterID);"
							);
					}
				}

				lockfunction = 0;
			}
		}
		if (line.find("Game.ProtoInput.OnInputLocked") != std::string::npos)
			lockfunction = 1;
		if (line.find("PlayerList.Count") != std::string::npos && lockfunction == 1)
			lockfunction = 2;
		if (line.find("PlayerList[i];") != std::string::npos && lockfunction == 2)
			lockfunction = 3;
		if (line.find("Game.ProtoInput.OnInputUnlocked") != std::string::npos)
			lockfunction = 4;
		if (line.find("PlayerList.Count") != std::string::npos && lockfunction == 4)
			lockfunction = 5;
		if (line.find("PlayerList[i];") != std::string::npos && lockfunction == 5)
		{
			lockfunction = 6;
			foundLockHooks.clear();
			foundLockMessageFilters.clear();
		}
			


		if (!skipLine)
			lines.push_back(line);
	}


	if (!GamePlayFound)
	{
		MessageBoxA( NULL, "Game.Play function missing. Unable to add new lines", "Error", MB_OK);
	}

	if (!OnLockFound)
	{
		MessageBoxA(NULL, "OnLock function missing. Unable to add OnLock settings", "Error", MB_OK);
	}

	input.close();


	// After processing all existing lines:


	std::ofstream output(path, std::ios::out | std::ios::trunc);
	if (!output)
	{
		MessageBoxA(NULL, "Failed to open file", "Error", MB_OK);
		return;
	}

	for (const auto& savedLine : lines)
		output << savedLine << '\n';
}


void Profile::ResetProfile(Profile& data)
{
	for (auto& hook : data.hooks)
	{
		hook.enabled = false;
	}
	for (auto& filter : data.messageFilters)
	{
		filter.enabled = false;
	}
	for (auto& option : data.JsBoolValues)
	{
		*option.second = false;
	}
	for (auto& hookOnLock : data.HookOnlock)
	{
		hookOnLock = false;
	}
	for (auto& filterOnLock : data.MessageFilterOnlock)
	{
		filterOnLock = false;
	}
	data.FocusLoopOnLock = false;

	data.allowMouseOutOfBounds = false;
	data.dinputToXinputRedirection = false;
	data.useOpenXinput = false;
	data.TranslateMKBtoXinput = false;
	data.TranslateXinputtoMKB = false;
	data.XinputtoMKBstickinvert = false;
	data.ScanOption = false;
	data.Shoulderswappoints = false;
	data.XAstatic = false;
	data.XAclick = false;
	data.XAmove = false;
	data.XBstatic = false;
	data.XBclick = false;
	data.XBmove = false;
	data.XXstatic = false;
	data.XXclick = false;
	data.XXmove = false;
	data.XYstatic = false;
	data.XYclick = false;
	data.XYmove = false;
	data.useFakeClipCursor = false;
	data.showCursorWhenImageUpdated = false; //default true
	data.drawFakeMouseCursor = false; //default true
	data.drawFakeCursorFix = false; //default true
	data.SetCursorPosHookMessages = false; //default true
	data.allowMouseOutOfBounds = false; //default true
	data.extendMouseBounds = false; //default true
	data.toggleFakeCursorVisibilityShortcut = false; //default true
	data.sendMouseMovementMessages = false; //default true
	data.sendMouseButtonMessages   = false; //default true
	data.sendMouseWheelMessages    = false; //default true
	data.sendKeyboardButtonMessages= false; //default true
	data.sendMouseDblClkMessages   = false; //default true
	data.focusMessageLoop          = false; //default off
	data.focusLoopSendWM_ACTIVATE  = false; //default off
	data.focusLoopSendWM_NCACTIVATE= false; //default off
	data.focusLoopSendWM_ACTIVATEAPP=false;//default off
	data.focusLoopSendWM_SETFOCUS  = false; //default off
	data.focusLoopSendWM_MOUSEACTIVATE=false;//default off
	data.blockedMessages.clear();
	argsBuf.clear();

	
}
void Profile::LoadFromFile(Profile& data, const std::string& name)
{
	std::ifstream file;
	file.open(GetFilePath(name), std::ios::in);

	if (file.fail())
	{
		MessageBoxA(NULL, "Failed to open file", "Error", MB_OK);
		return;
	}

	//reset
	Profile::ResetProfile(data);

	std::string line;//all lines saved here
    while (std::getline(file, line))  
    {  
       if (line.find('=') != std::string::npos)  
       {  
            if (line.find("Game.StartArguments =") != std::string::npos)  
            {  
               const auto quotePos = line.find('"');  
               if (quotePos == std::string::npos)  
                   continue;  

               const auto endQuotePos = line.find('"', quotePos + 1);  
               if (endQuotePos == std::string::npos)  
                   continue;  

               std::string startaaaargs = line.substr(quotePos + 1, endQuotePos - quotePos - 1);  
			   
			   argsBuf = startaaaargs;
			   argsBuf.resize(128);

			   startargs = s2wstr(startaaaargs);
			   
            }  

			if (line.find("Game.ProtoInput.InjectRuntime_RemoteLoadMethod = true") != std::string::npos)
			{
				selectedRuntimeInjectionType = RuntimeInjectionType::REMOTE_LOAD_LIBRARY_INJECTION;
			}
			else if (line.find("Game.ProtoInput.InjectRuntime_EasyHookMethod = true") != std::string::npos)
			{
				selectedRuntimeInjectionType = RuntimeInjectionType::EASYHOOK_INJECTION;
			}
			else if (line.find("Game.ProtoInput.InjectRuntime_EasyHookStealthMethod = true") != std::string::npos)
			{
				selectedRuntimeInjectionType = RuntimeInjectionType::EASYHOOK_STEALTH_INJECTION;
			}
			//hooks
			for (auto& hook : data.hooks)
			{
				if (line.find(hook.name) != std::string::npos)
				{
					if (line.find("true") != std::string::npos)
					{
						hook.enabled = true;
					}
				}
			}


			//messagefilters
			for (auto& filter : data.messageFilters)
			{
				if (line.find(filter.name) != std::string::npos)
				{
					if (line.find("true") != std::string::npos)
					{
						filter.enabled = true;
					}
					else if (line.find("false") != std::string::npos)
					{
						filter.enabled = false;
					}
				}
			}


			// bool misc

			if (line.find("Game.ProtoInput.ReRegisterInput") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.Reregisterinput = true;
				}
				else data.Reregisterinput = false;
			}

			if (line.find("Game.ProtoInput.PutMouseInsideWindow") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.putMouseInsideWindow = true;
				}
				else data.putMouseInsideWindow = false;
			}
			if (line.find("Game.ProtoInput.MessageSubWindows") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.SendMessagesToSubWindows = true;
				}
				else data.SendMessagesToSubWindows = false;
			}
			if (line.find("Game.ProtoInput.UseDinputRedirection") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.dinputToXinputRedirection = true;
				}
				else data.dinputToXinputRedirection = false;
			}
			if (line.find("Game.ProtoInput.UseDinputRedirection") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.dinputToXinputRedirection = true;
				}
				else data.dinputToXinputRedirection = false;
			}

			if (line.find("Game.ProtoInput.UseOpenXinput") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.useOpenXinput = true;
				}
				else data.useOpenXinput = false;
			}
			if (line.find("Game.ProtoInput.TranslateMKBtoXinput") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.TranslateMKBtoXinput = true;
				}
				else data.TranslateMKBtoXinput = false;
			}
			if (line.find("Game.ProtoInput.TranslateXinputtoMKB") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.TranslateXinputtoMKB = true;
				}
				else data.TranslateXinputtoMKB = false;
			}
			if (line.find("Game.ProtoInput.TranslateXSwapSticks") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XinputtoMKBstickinvert = true;
				}
				else data.XinputtoMKBstickinvert = false;
			}
			if (line.find("Game.ProtoInput.TranslateXScanner") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.ScanOption = true;
				}
				else data.ScanOption = false;
			}
			if (line.find("Game.ProtoInput.TranslateXShouldersNextPoint") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.Shoulderswappoints = true;
				}
				else data.Shoulderswappoints = false;
			}
			if (line.find("Game.ProtoInput.TranslateXAstatic") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XAstatic = true;
				}
				else data.XAstatic = false;
			}
			if (line.find("Game.ProtoInput.TranslateXAPointClick") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XAclick = true;
				}
				else data.XAclick = false;
			}
			if (line.find("Game.ProtoInput.TranslateXAPointMove") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XAmove = true;
				}
				else data.XAmove = false;
			}
			if (line.find("Game.ProtoInput.TranslateXBstatic") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XBstatic = true;
				}
				else data.XBstatic = false;
			}
			if (line.find("Game.ProtoInput.TranslateXBPointClick") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XBclick = true;
				}
				else data.XBclick = false;
			}
			if (line.find("Game.ProtoInput.TranslateXBPointMove") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XBmove = true;
				}
				else data.XBmove = false;
			}
			if (line.find("Game.ProtoInput.TranslateXXstatic") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XXstatic = true;
				}
				else data.XXstatic = false;
			}
			if (line.find("Game.ProtoInput.TranslateXXPointClick") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XXclick = true;
				}
				else data.XXclick = false;
			}
			if (line.find("Game.ProtoInput.TranslateXXPointMove") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XXmove = true;
				}
				else data.XXmove = false;
			}
			if (line.find("Game.ProtoInput.TranslateXYstatic") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XYstatic = true;
				}
				else data.XYstatic = false;
			}
			if (line.find("Game.ProtoInput.TranslateXYPointClick") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XYclick = true;
				}
				else data.XYclick = false;
			}
			if (line.find("Game.ProtoInput.TranslateXYPointMove") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.XYmove = true;
				}
				else data.XYmove = false;
			}
			if (line.find("Game.ProtoInput.ClipCursorHookCreatesFakeClip") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.useFakeClipCursor = true;
				}
				else data.useFakeClipCursor = false;
			}
			if (line.find("Game.ProtoInput.DontShowCursorWhenImageUpdated") != std::string::npos)
			{
				if (line.find("true") != std::string::npos) //correct?
				{
					data.showCursorWhenImageUpdated = true;
				}
				else data.showCursorWhenImageUpdated = false;
			}
			if (line.find("Game.ProtoInput.DrawFakeCursor") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.drawFakeMouseCursor = true;
				}
				else data.drawFakeMouseCursor = false;
			}
			if (line.find("Game.ProtoInput.DrawFakeCursorFix") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.drawFakeCursorFix = true;
				}
				else data.drawFakeCursorFix = false;
			}
			if (line.find("Game.ProtoInput.SetCursorPosHookAlsoMessage") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.SetCursorPosHookMessages = true;
				}
				else data.SetCursorPosHookMessages = false;
			}
			if (line.find("Game.ProtoInput.AllowFakeCursorOutOfBounds") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.allowMouseOutOfBounds = true;
				}
				else data.allowMouseOutOfBounds = false;
			}
			if (line.find("Game.ProtoInput.ExtendFakeCursorBounds") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.extendMouseBounds = true;
				}
				else data.extendMouseBounds = false;
			}
			if (line.find("Game.ProtoInput.EnableToggleFakeCursorVisibilityShortcut") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.toggleFakeCursorVisibilityShortcut = true;
				}
				else data.toggleFakeCursorVisibilityShortcut = false;
			}
			if (line.find("Game.ProtoInput.SendMouseMovementMessages") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.sendMouseMovementMessages = true;
				}
				else data.sendMouseMovementMessages = false;
			}
			if (line.find("Game.ProtoInput.SendMouseButtonMessages") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.sendMouseButtonMessages = true;
				}
				else data.sendMouseButtonMessages = false;
			}
			if (line.find("Game.ProtoInput.SendMouseWheelMessages") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.sendMouseWheelMessages = true;
				}
				else data.sendMouseWheelMessages = false;
			}
			if (line.find("Game.ProtoInput.SendKeyboardButtonMessages") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.sendKeyboardButtonMessages = true;
				}
				else data.sendKeyboardButtonMessages = false;
			}
			if (line.find("Game.ProtoInput.SendMouseDblClkMessages") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.sendMouseDblClkMessages = true;
				}
				else data.sendMouseDblClkMessages = false;
			}
			if (line.find("Game.ProtoInput.EnableFocusMessageLoop") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.focusMessageLoop = true;
				}
				else data.focusMessageLoop = false;
			}
			if (line.find("Game.ProtoInput.FocusLoop_WM_ACTIVATE") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.focusLoopSendWM_ACTIVATE = true;
				}
				else data.focusLoopSendWM_ACTIVATE = false;
			}
			if (line.find("Game.ProtoInput.FocusLoop_WM_ACTIVATEAPP") != std::string::npos)
			{
				if (line.find("true") != std::string::npos)
				{
					data.focusLoopSendWM_ACTIVATEAPP = true;
				}
				else data.focusLoopSendWM_ACTIVATEAPP = false;
			}

			//ints misc
			if (line.find("Game.ProtoInput.TranslateXSensitivity") != std::string::npos)
			{
				data.XinputtoMKBsens = std::stoi(line.substr(line.find('=') + 1));
			}
			if (line.find("Game.ProtoInput.TranslateXDeadzone") != std::string::npos)
			{
				data.XinputtoMKBDeadzone = std::stoi(line.substr(line.find('=') + 1));
			}
			if (line.find("Game.ProtoInput.FocusLoopIntervalMilliseconds") != std::string::npos)
			{
				data.focuslooptimer = std::stoi(line.substr(line.find('=') + 1));
			}

			if (line.find("Game.ProtoInput.TranslateXButtonA") != std::string::npos)
			{
				data.XinputtoMKBAkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonB") != std::string::npos)
			{
				data.XinputtoMKBBkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonX") != std::string::npos)
			{
				data.XinputtoMKBXkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonY") != std::string::npos)
			{
				data.XinputtoMKBYkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonRS") != std::string::npos)
			{
				data.XinputtoMKBRSkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonLS") != std::string::npos)
			{
				data.XinputtoMKBLSkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonRight") != std::string::npos)
			{
				data.XinputtoMKBrightkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonLeft") != std::string::npos)
			{
				data.XinputtoMKBleftkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonUp") != std::string::npos)
			{
				data.XinputtoMKBupkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonDown") != std::string::npos)
			{
				data.XinputtoMKBdownkey = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXStickR") != std::string::npos)
			{
				data.XinputtoMKBstickR = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXStickRight") != std::string::npos)
			{
				data.XinputtoMKBstickright = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXStickLeft") != std::string::npos)
			{
				data.XinputtoMKBstickleft = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXStickUp") != std::string::npos)
			{
				data.XinputtoMKBstickup = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXStickDown") != std::string::npos)
			{
				data.XinputtoMKBstickdown = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonOption") != std::string::npos)
			{
				data.XinputtoMKBoption = ParseNucleusKey(line);
			}
			if (line.find("Game.ProtoInput.TranslateXButtonStart") != std::string::npos)
			{
				data.XinputtoMKBstart = ParseNucleusKey(line);
			}

		}
			//hooks on lock
		if (line.find("ProtoInput.InstallHook") != std::string::npos)
		{
			for (const auto& hook : data.hooks)
			{
				if (line.find(hook.uiLabel) != std::string::npos)
				{
					data.HookOnlock[hook.id] = true;
				}
			}
		}

			//messagefilters on lock
		if (line.find("ProtoInput.EnableMessageFilter") != std::string::npos)
		{
			for (const auto& filter : data.messageFilters)
			{
				if (line.find(filter.uiLabel) != std::string::npos)
				{
					data.MessageFilterOnlock[filter.id] = true;
				}
			}
		}



		if (line.find("Game.ProtoInput.BlockedMessages") != std::string::npos)
		{
			data.blockedMessages.clear();

			const std::size_t openBracket = line.find('[');
			const std::size_t closeBracket = line.find(']', openBracket);

			if (openBracket == std::string::npos ||
				closeBracket == std::string::npos)
			{
				return;
			}

			std::string values = line.substr(
				openBracket + 1,
				closeBracket - openBracket - 1
			);

			std::stringstream stream(values);
			std::string item;

			while (std::getline(stream, item, ','))
			{
				unsigned int value = 0;
				item.erase(
					0,
					item.find_first_not_of(" \t")
				);

				if (item.compare(0, 2, "0x") == 0 ||
					item.compare(0, 2, "0X") == 0)
				{
					item = item.substr(2);
				}

				std::istringstream converter(item);
				converter >> std::hex >> value;

				if (!converter.fail())
				{
					data.blockedMessages.push_back(value);
				}
			}
		}


		//looptimer on lock
		if (line.find("ProtoInput.StartFocusMessageLoop") != std::string::npos)
		{
			const std::size_t open = line.find('(');
			const std::size_t close = line.find(')', open);

			if (open != std::string::npos && close != std::string::npos)
			{
				std::string args = line.substr(open + 1, close - open - 1);

				// Remove player-instance argument
				const std::size_t comma = args.find(',');
				if (comma != std::string::npos)
					args.erase(0, comma + 1);

				std::stringstream stream(args);
				std::string part;

				std::getline(stream, part, ',');
				data.focuslooptimer =
					std::stoi(part);

				std::getline(stream, part, ',');
				data.focusLoopSendWM_ACTIVATE =
					part.find("true") != std::string::npos;

				std::getline(stream, part, ',');
				data.focusLoopSendWM_NCACTIVATE =
					part.find("true") != std::string::npos;

				std::getline(stream, part, ',');
				data.focusLoopSendWM_ACTIVATEAPP =
					part.find("true") != std::string::npos;

				std::getline(stream, part, ',');
				data.focusLoopSendWM_SETFOCUS =
					part.find("true") != std::string::npos;

				std::getline(stream, part, ',');
				data.focusLoopSendWM_MOUSEACTIVATE =
					part.find("true") != std::string::npos;

				data.FocusLoopOnLock = true;
			}
		}
	}

	file.close();
}

bool Profile::DoesProfileFileAlreadyExist(const std::string& name)
{
	return exists(GetFilePath(name));
}

std::vector<std::string> Profile::GetAllProfiles()
{
	std::vector<std::string> profiles{};

	for (const auto& entry : std::filesystem::directory_iterator(GetProfilesFolderPath()))
	{
		if (entry.is_regular_file() && entry.path().extension() == ".js")
		profiles.push_back(entry.path().filename().string());
	}

	return profiles;
}

}