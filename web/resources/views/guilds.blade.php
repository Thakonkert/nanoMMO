<x-layout>
    <h1>Guild Rankings</h1>
    <table>
        <thead>
            <tr>
                <th>#</th>
                <th>Name</th>
                <th>World</th>
                <th>Leader</th>
                <th>Members</th>
                <th>Experience</th>
            </tr>
        </thead>
        <tbody>
            @forelse ($guilds as $guild)
                <tr>
                    <td>{{ $loop->iteration }}</td>
                    <td>{{ $guild->name }}</td>
                    <td>{{ $guild->world }}</td>
                    <td>{{ $guild->leader ?? 'None' }}</td>
                    <td>{{ $guild->member_count }}</td>
                    <td>{{ $guild->experience }}</td>
                </tr>
            @empty
                <tr>
                    <td colspan="6">No guilds yet.</td>
                </tr>
            @endforelse
        </tbody>
    </table>
</x-layout>