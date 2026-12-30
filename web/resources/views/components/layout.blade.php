<!doctype html>
<html lang="en">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <meta name="color-scheme" content="light dark">
    <title>{{ config('app.name') }}</title>
    <link rel="stylesheet" href="https://cdn.jsdelivr.net/npm/@picocss/pico@2.1.1/css/pico.classless.min.css">
    <style>
        nav, nav ul { flex-wrap: wrap; }
        main { overflow-x: auto; }
    </style>
</head>
<body>
    <header>
        <nav>
            <ul>
                <li><strong><a href="/">{{ config('app.name') }}</a></strong></li>
            </ul>
            <ul>
                @if (config('nanommo.play_url'))
                    <li><a href="{{ config('nanommo.play_url') }}">Play</a></li>
                @endif
                <li><a href="/">Rankings</a></li>
                <li><a href="/guilds">Guilds</a></li>
                <li><a href="/shop">Shop</a></li>
                @can('admin')
                    <li><a href="/reports">Reports</a></li>
                @endcan
                @auth
                    <li>{{ auth()->user()->username }}</li>
                    <li>
                        <form method="post" action="/logout">
                            @csrf
                            <button>Log out</button>
                        </form>
                    </li>
                @else
                    <li><a href="/login">Log in</a></li>
                    <li><a href="/register">Create account</a></li>
                @endauth
            </ul>
        </nav>
    </header>
    <main>
        {{ $slot }}
    </main>
    <footer>
        <small>
            nanoMMO is an open-source MMORPG built from scratch in C++. Its code is on
            <a href="https://github.com/nanoMMO/nanoMMO">GitHub</a>, and
            <a href="https://nanommo.github.io/">the docs</a> explain how it works.
        </small>
    </footer>
</body>
</html>
