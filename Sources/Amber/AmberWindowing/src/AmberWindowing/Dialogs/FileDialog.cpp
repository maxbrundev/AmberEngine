#include "Amberpch.h"

#include "AmberWindowing/Dialogs/FileDialog.h"

#include <filesystem>

#include <Windows.h>

AmberWindowing::Dialogs::FileDialog::FileDialog(std::function<int(tagOFNA*)> p_callback, const std::string& p_dialogTitle) :
m_callback(p_callback),
m_dialogTitle(p_dialogTitle),
m_initialDirectory("")
{
}

void AmberWindowing::Dialogs::FileDialog::SetInitialDirectory(const std::string& p_initialDirectory)
{
	m_initialDirectory = p_initialDirectory;
}

void AmberWindowing::Dialogs::FileDialog::Show(EExplorerFlags p_flags)
{
	OPENFILENAME ofn;

	if (!m_initialDirectory.empty())
	{
		m_filepath = m_initialDirectory;
	}

	m_filepath.resize(MAX_PATH);

	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = NULL; // A window handle can be set here to center the dialog over that window.
	ofn.lpstrFilter = m_filter.c_str();
	ofn.lpstrFile = m_filepath.data();
	ofn.nMaxFile = MAX_PATH;
	ofn.lpstrTitle = m_dialogTitle.c_str();

	if (!m_initialDirectory.empty())
	{
		ofn.lpstrInitialDir = m_initialDirectory.c_str();
	}

	ofn.Flags = static_cast<DWORD>(p_flags);

	m_succeeded = m_callback(&ofn);

	if (!m_succeeded)
	{
		HandleError();
	}
	else
	{
		m_filepath = m_filepath.c_str();
	}

	// Extract the file name from the file path.
	m_filename.clear();

	for (auto it = m_filepath.rbegin(); it != m_filepath.rend() && *it != '\\' && *it != '/'; ++it)
	{
		m_filename += *it;
	}

	std::reverse(m_filename.begin(), m_filename.end());
}

bool AmberWindowing::Dialogs::FileDialog::HasSucceeded() const
{
	return m_succeeded;
}

std::string AmberWindowing::Dialogs::FileDialog::GetSelectedFileName()
{
	return m_filename;
}

std::string AmberWindowing::Dialogs::FileDialog::GetSelectedFilePath()
{
	return m_filepath;
}

std::string AmberWindowing::Dialogs::FileDialog::GetErrorInfo()
{
	return m_error;
}

bool AmberWindowing::Dialogs::FileDialog::IsFileExisting() const
{
	return std::filesystem::exists(m_filepath);
}

void AmberWindowing::Dialogs::FileDialog::HandleError()
{
	switch (CommDlgExtendedError())
	{
	case CDERR_DIALOGFAILURE:    m_error = "CDERR_DIALOGFAILURE";   break;
	case CDERR_FINDRESFAILURE:   m_error = "CDERR_FINDRESFAILURE";  break;
	case CDERR_INITIALIZATION:   m_error = "CDERR_INITIALIZATION";  break;
	case CDERR_LOADRESFAILURE:   m_error = "CDERR_LOADRESFAILURE";  break;
	case CDERR_LOADSTRFAILURE:   m_error = "CDERR_LOADSTRFAILURE";  break;
	case CDERR_LOCKRESFAILURE:   m_error = "CDERR_LOCKRESFAILURE";  break;
	case CDERR_MEMALLOCFAILURE:  m_error = "CDERR_MEMALLOCFAILURE"; break;
	case CDERR_MEMLOCKFAILURE:   m_error = "CDERR_MEMLOCKFAILURE";  break;
	case CDERR_NOHINSTANCE:      m_error = "CDERR_NOHINSTANCE";     break;
	case CDERR_NOHOOK:           m_error = "CDERR_NOHOOK";          break;
	case CDERR_NOTEMPLATE:       m_error = "CDERR_NOTEMPLATE";      break;
	case CDERR_STRUCTSIZE:       m_error = "CDERR_STRUCTSIZE";      break;
	case FNERR_BUFFERTOOSMALL:   m_error = "FNERR_BUFFERTOOSMALL";  break;
	case FNERR_INVALIDFILENAME:  m_error = "FNERR_INVALIDFILENAME"; break;
	case FNERR_SUBCLASSFAILURE:  m_error = "FNERR_SUBCLASSFAILURE"; break;
	default:                     m_error = "You cancelled.";
	}
}
