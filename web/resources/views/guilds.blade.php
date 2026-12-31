<x-layout title="Guild Rankings">
    <h1>Guild Rankings</h1>
    <div class="scroll" tabindex="0" role="region" aria-label="Guild Rankings"><table>
        <thead>
            <tr>
                <th class="place">#</th>
                <th>Name</th>
                <th>World</th>
                <th>Leader</th>
                <th class="number">Members</th>
                <th class="number">Experience</th>
            </tr>
        </thead>
        <tbody>
            @forelse ($guilds as $guild)
                <tr>
                    <td class="place">{{ $loop->iteration }}</td>
                    <td class="name">{{ $guild->name }}</td>
                    <td>{{ $guild->world }}</td>
                    <td>{{ $guild->leader ?? 'None' }}</td>
                    <td class="number">{{ $guild->member_count }}</td>
                    <td class="number">{{ number_format($guild->experience) }}</td>
                </tr>
            @empty
                <tr>
                    <td class="empty" colspan="6">No guilds yet.</td>
                </tr>
            @endforelse
        </tbody>
    </table></div>
</x-layout>
