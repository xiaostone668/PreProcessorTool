#pragma once

// ParasolidWorker protocol (learning stub)
//
// The idea is to keep Parasolid integration optional and isolated:
// - Main GUI process prepares:
//   - input STEP file path (already exported from XDE doc if needed)
//   - params JSON
// - Worker process runs Parasolid repair and writes:
//   - output STEP file path
//   - report JSON
//
// This header documents the JSON schema; implementation can be added later
// without affecting the OCCT/XDE mainline.

/*
Request JSON (params.json):
{
  "inputStep": "D:/.../input.step",
  "outputStep": "D:/.../output_fixed.step",
  "options": {
    "sewingTolerance": 0.001,
    "healingLevel": "default"
  }
}

Response JSON (worker_report.json):
{
  "ok": true,
  "backend": "ParasolidWorker",
  "message": "repaired",
  "metrics": {
    "timeMs": 1234
  }
}
*/

