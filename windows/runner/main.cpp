#include <flutter/dart_project.h>
#include <flutter/flutter_view_controller.h>
#include <windows.h>

#include <algorithm>
#include <string>
#include <vector>

#include "flutter_window.h"
#include "utils.h"

int APIENTRY wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE prev,
                      _In_ wchar_t *command_line, _In_ int show_command) {
  if (!::AttachConsole(ATTACH_PARENT_PROCESS) && ::IsDebuggerPresent()) {
    CreateAndAttachConsole();
  }

  ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

  flutter::DartProject project(L"data");

  std::vector<std::string> command_line_arguments =
      GetCommandLineArguments();

  project.set_dart_entrypoint_arguments(std::move(command_line_arguments));

  FlutterWindow window(project);

  // Get available desktop area, excluding the taskbar.
  RECT work_area;
  SystemParametersInfo(SPI_GETWORKAREA, 0, &work_area, 0);

  int screen_width = work_area.right - work_area.left;
  int screen_height = work_area.bottom - work_area.top;

  // Open at 75% of the available screen resolution.
  int window_width = static_cast<int>(screen_width * 0.75);
  int window_height = static_cast<int>(screen_height * 0.75);

  // Minimum size, without exceeding the available screen.
  window_width = std::min(screen_width, std::max(window_width, 900));
  window_height = std::min(screen_height, std::max(window_height, 600));

  // Center the window.
  int window_x = work_area.left + (screen_width - window_width) / 2;
  int window_y = work_area.top + (screen_height - window_height) / 2;

  Win32Window::Point origin(window_x, window_y);
  Win32Window::Size size(window_width, window_height);

  if (!window.Create(L"CloudStreamX", origin, size)) {
    return EXIT_FAILURE;
  }

  window.SetQuitOnClose(true);

  ::MSG msg;
  while (::GetMessage(&msg, nullptr, 0, 0)) {
    ::TranslateMessage(&msg);
    ::DispatchMessage(&msg);
  }

  ::CoUninitialize();
  return EXIT_SUCCESS;
}
