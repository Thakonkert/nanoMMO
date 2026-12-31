<x-layout title="Shop">
    <h1>Shop</h1>
    <p>
        There are no real payments here. The prices are in aurei, which the world takes from the
        character you pick as it hands them the item in the game, within ten seconds while they play,
        or as they next enter the world.
    </p>
    <form method="post" action="/shop">
        @csrf
        <label>
            Character
            <select name="character" required>
                @foreach ($characters as $character)
                    <option value="{{ $character->id }}" @selected(old('character') == $character->id)>
                        {{ $character->name }} in {{ $character->world }}, with {{ number_format($character->gold ?? 0) }} aurei
                    </option>
                @endforeach
            </select>
            @error('item')
                <small>{{ $message }}</small>
            @enderror
        </label>
        <ul class="wares">
            @foreach ($items as $id => $item)
                <li>
                    <span class="hollow">
                        @if (is_file(public_path("images/items/{$id}.webp")))
                            <img src="/images/items/{{ $id }}.webp" width="192" height="192" alt="" loading="lazy">
                        @endif
                    </span>
                    <span>
                        <span class="name">{{ $item['name'] }}</span>
                        <span class="gold">{{ number_format($item['price']) }} aurei</span>
                    </span>
                    <button name="item" value="{{ $id }}" aria-label="Buy {{ $item['name'] }}">Buy</button>
                </li>
            @endforeach
        </ul>
    </form>
    <h2>Deliveries</h2>
    <div class="scroll" tabindex="0" role="region" aria-label="Deliveries"><table>
        <thead>
            <tr>
                <th>Bought</th>
                <th>For</th>
                <th>Item</th>
                <th>Price</th>
                <th>Delivered</th>
            </tr>
        </thead>
        <tbody>
            @forelse ($deliveries as $delivery)
                <tr>
                    <td class="whole">{{ $delivery->created_at }}</td>
                    <td>{{ $delivery->name }}</td>
                    <td class="name">{{ $items[$delivery->item]['name'] ?? $delivery->item }}</td>
                    <td class="whole">{{ number_format($delivery->price) }} aurei</td>
                    <td class="whole">{{ $delivery->refused_at ? 'Refused, as the aurei fell short' : ($delivery->delivered_at ?? 'Waiting') }}</td>
                </tr>
            @empty
                <tr>
                    <td class="empty" colspan="5">What you buy shows here.</td>
                </tr>
            @endforelse
        </tbody>
    </table></div>
</x-layout>
