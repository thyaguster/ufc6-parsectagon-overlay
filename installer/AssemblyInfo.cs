// SPDX-License-Identifier: GPL-2.0-only
using System.Reflection;
#if OVERLAY_UPDATER
[assembly: AssemblyTitle("UFC 6 Parsectagon Overlay Updates")]
#else
[assembly: AssemblyTitle("UFC 6 Parsectagon Overlay Setup")]
#endif
[assembly: AssemblyProduct("UFC 6 Parsectagon Overlay")]
[assembly: AssemblyDescription("Install, update, or remove UFC 6 Parsectagon Overlay for supported PORTHEON engines.")]
// The version comes from src/overlay_version.h (see overlay-version.ps1).
