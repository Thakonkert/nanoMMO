<x-layout title="Rankings">
    <div class="top">
        <h1>Rankings</h1>
        @if (config('nanommo.play_url'))
            <div class="actions">
                <a class="button main" href="{{ config('nanommo.play_url') }}">Play in your browser</a>
                <a class="button" href="https://github.com/nanoMMO/nanoMMO/releases/latest">Download the game</a>
            </div>
        @endif
    </div>
    <div class="scroll" tabindex="0" role="region" aria-label="Rankings"><table>
        <thead>
            <tr>
                <th class="place">#</th>
                <th>Name</th>
                <th>World</th>
                <th class="number">Level</th>
                <th class="number">Experience</th>
            </tr>
        </thead>
        <tbody>
            @forelse ($players as $player)
                <tr>
                    <td class="place">{{ $loop->iteration }}</td>
                    <td class="name">
                        @if ($player->account_id === auth()->id())
                            <mark>{{ $player->name }}</mark>
                        @else
                            {{ $player->name }}
                        @endif
                    </td>
                    <td>{{ $player->world }}</td>
                    <td class="number">{{ $player->level }}</td>
                    <td class="number">{{ number_format($player->experience) }}</td>
                </tr>
            @empty
                <tr>
                    <td class="empty" colspan="5">No one has played yet.</td>
                </tr>
            @endforelse
        </tbody>
    </table></div>
</x-layout>
