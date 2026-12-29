// Tell the page when main() has finished, including after Asyncify resumes it.
Module['onExit'] = function () { Module['onGameOver'](); };
